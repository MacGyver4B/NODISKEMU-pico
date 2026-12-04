/* NODISKEMU-pico - petSD2: QSPI PSRAM on chip select 1

   The sequence follows the RP2350 datasheet (QMI direct mode) and the
   APS6404L data sheet: leave QPI mode, read the ID (Known Good Die $5D,
   size in the EID), enter QPI mode, set the timing of memory window 1 and
   make it writable.  The timing is computed from the system clock, so a
   different clock needs no change in the code (see psram_retime()).

   This program is free software; you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation; version 2 of the License only.
*/

#include "hardware/clocks.h"
#include "hardware/gpio.h"
#include "hardware/structs/qmi.h"
#include "hardware/structs/xip_ctrl.h"
#include "hardware/sync.h"
#include "pico/platform.h"
#include "psram.h"

#ifndef PSRAM_CS_PIN
#  define PSRAM_CS_PIN 8            /* Olimex RP2350-PICO2-XXL */
#endif

#define PSRAM_MAX_HZ   109000000    /* APS6404L: 133 MHz, with margin */
#define PSRAM_MAX_SEL  8000         /* ns: longest chip select (refresh) */
#define PSRAM_MIN_DES  18           /* ns: shortest deselect */

static uint32_t size_found;
static int timed_out;     /* the QMI did not answer (e.g. in an emulator) */

static void __no_inline_not_in_flash_func(direct_wait)(void) {
  for (uint32_t n = 0; qmi_hw->direct_csr & QMI_DIRECT_CSR_BUSY_BITS; n++)
    if (n > 100000) {
      timed_out = 1;
      return;
    }
}

/* one command byte in direct mode, quad or serial */
static void __no_inline_not_in_flash_func(direct_cmd)(uint8_t cmd, int quad) {
  qmi_hw->direct_csr |= QMI_DIRECT_CSR_ASSERT_CS1N_BITS;
  qmi_hw->direct_tx = (quad ? (QMI_DIRECT_TX_OE_BITS |
                               QMI_DIRECT_TX_IWIDTH_VALUE_Q << QMI_DIRECT_TX_IWIDTH_LSB) : 0) | cmd;
  direct_wait();
  (void)qmi_hw->direct_rx;
  qmi_hw->direct_csr &= ~QMI_DIRECT_CSR_ASSERT_CS1N_BITS;
}

/* ID of the chip: returns the EID byte, *kgd the Known Good Die byte */
static uint8_t __no_inline_not_in_flash_func(read_id)(uint8_t *kgd) {
  uint8_t eid = 0;

  qmi_hw->direct_csr |= QMI_DIRECT_CSR_ASSERT_CS1N_BITS;
  for (int i = 0; i < 7; i++) {
    qmi_hw->direct_tx = (i == 0) ? 0x9f : 0xff;
    for (uint32_t n = 0; !(qmi_hw->direct_csr & QMI_DIRECT_CSR_TXEMPTY_BITS); n++)
      if (n > 100000) {
        timed_out = 1;
        break;
      }
    direct_wait();
    uint8_t b = (uint8_t)qmi_hw->direct_rx;
    if (i == 5)
      *kgd = b;
    else if (i == 6)
      eid = b;
  }
  qmi_hw->direct_csr &= ~QMI_DIRECT_CSR_ASSERT_CS1N_BITS;
  return eid;
}

static void __no_inline_not_in_flash_func(set_timing)(void) {
  uint32_t hz = clock_get_hz(clk_sys);
  uint32_t div = (hz + PSRAM_MAX_HZ - 1) / PSRAM_MAX_HZ;
  if (div < 2 && hz > 100000000)
    div = 2;
  if (div < 1)
    div = 1;
  uint32_t rxdelay = div + ((hz / div > 100000000) ? 1 : 0);
  /* clock periods from nanoseconds, rounded so that limits hold */
  uint64_t ps = 1000000000000ull / hz;                     /* period in ps */
  uint32_t max_select = (uint32_t)(((uint64_t)PSRAM_MAX_SEL * 1000) / (ps * 64));
  uint32_t min_deselect = (uint32_t)(((uint64_t)PSRAM_MIN_DES * 1000 + ps - 1) / ps);
  if (min_deselect > (div + 1) / 2)
    min_deselect -= (div + 1) / 2;
  else
    min_deselect = 0;
  if (max_select > 63)
    max_select = 63;
  if (min_deselect > 31)
    min_deselect = 31;

  qmi_hw->m[1].timing = 1u << QMI_M1_TIMING_COOLDOWN_LSB |
                        QMI_M1_TIMING_PAGEBREAK_VALUE_1024 << QMI_M1_TIMING_PAGEBREAK_LSB |
                        max_select << QMI_M1_TIMING_MAX_SELECT_LSB |
                        min_deselect << QMI_M1_TIMING_MIN_DESELECT_LSB |
                        rxdelay << QMI_M1_TIMING_RXDELAY_LSB |
                        div << QMI_M1_TIMING_CLKDIV_LSB;
}

static uint32_t __no_inline_not_in_flash_func(setup)(void) {
  uint8_t kgd = 0, eid;
  uint32_t size = 0;

  qmi_hw->direct_csr = 30 << QMI_DIRECT_CSR_CLKDIV_LSB | QMI_DIRECT_CSR_EN_BITS;
  direct_wait();
  direct_cmd(0xf5, 1);              /* leave QPI mode, if it was on */
  eid = read_id(&kgd);
  if (kgd == 0x5d && !timed_out) {
    uint8_t density = eid >> 5;
    size = 1024u * 1024u;
    if (eid == 0x26 || density == 2)
      size *= 8;
    else if (density == 1)
      size *= 4;
    else if (density == 0)
      size *= 2;
    direct_cmd(0x66, 0);            /* reset enable */
    direct_cmd(0x99, 0);            /* reset */
    direct_cmd(0x35, 0);            /* enter QPI mode */

    set_timing();
    qmi_hw->m[1].rfmt = QMI_M1_RFMT_PREFIX_WIDTH_VALUE_Q << QMI_M1_RFMT_PREFIX_WIDTH_LSB |
                        QMI_M1_RFMT_ADDR_WIDTH_VALUE_Q << QMI_M1_RFMT_ADDR_WIDTH_LSB |
                        QMI_M1_RFMT_SUFFIX_WIDTH_VALUE_Q << QMI_M1_RFMT_SUFFIX_WIDTH_LSB |
                        QMI_M1_RFMT_DUMMY_WIDTH_VALUE_Q << QMI_M1_RFMT_DUMMY_WIDTH_LSB |
                        QMI_M1_RFMT_DATA_WIDTH_VALUE_Q << QMI_M1_RFMT_DATA_WIDTH_LSB |
                        QMI_M1_RFMT_PREFIX_LEN_VALUE_8 << QMI_M1_RFMT_PREFIX_LEN_LSB |
                        6u << QMI_M1_RFMT_DUMMY_LEN_LSB;
    qmi_hw->m[1].rcmd = 0xeb;       /* quad fast read */
    qmi_hw->m[1].wfmt = QMI_M1_WFMT_PREFIX_WIDTH_VALUE_Q << QMI_M1_WFMT_PREFIX_WIDTH_LSB |
                        QMI_M1_WFMT_ADDR_WIDTH_VALUE_Q << QMI_M1_WFMT_ADDR_WIDTH_LSB |
                        QMI_M1_WFMT_SUFFIX_WIDTH_VALUE_Q << QMI_M1_WFMT_SUFFIX_WIDTH_LSB |
                        QMI_M1_WFMT_DUMMY_WIDTH_VALUE_Q << QMI_M1_WFMT_DUMMY_WIDTH_LSB |
                        QMI_M1_WFMT_DATA_WIDTH_VALUE_Q << QMI_M1_WFMT_DATA_WIDTH_LSB |
                        QMI_M1_WFMT_PREFIX_LEN_VALUE_8 << QMI_M1_WFMT_PREFIX_LEN_LSB;
    qmi_hw->m[1].wcmd = 0x38;       /* quad write */
  }
  qmi_hw->direct_csr = 0;
  return size;
}

/* the size the ID claims, checked with patterns: a chip that answers for a
   smaller size repeats itself (aliasing), a missing one gives no pattern */
static uint32_t check_size(uint32_t claimed) {
  /* through the uncached window, else the XIP cache would answer */
  volatile uint32_t *p = (volatile uint32_t *)PSRAM_BASE_NOCACHE;
  uint32_t size = 0;

  /* markers at the end of each size, the largest first: on a smaller chip
     the smaller sizes overwrite the copies of the larger ones */
  for (uint32_t s = claimed; s >= 1024u * 1024u; s /= 2)
    p[(s - 4) / 4] = 0x50534d00u ^ s;
  p[0] = 0xa5c3e17bu;
  for (uint32_t s = 1024u * 1024u; s <= claimed; s *= 2) {
    if (p[(s - 4) / 4] != (0x50534d00u ^ s) || p[0] != 0xa5c3e17bu)
      break;
    size = s;
  }
  return size;
}

uint32_t psram_init(void) {
  uint32_t claimed;
  uint32_t irq = save_and_disable_interrupts();

  gpio_set_function(PSRAM_CS_PIN, GPIO_FUNC_XIP_CS1);
  claimed = setup();
  if (claimed)
    hw_set_bits(&xip_ctrl_hw->ctrl, XIP_CTRL_WRITABLE_M1_BITS);
  restore_interrupts(irq);

  size_found = claimed ? check_size(claimed) : 0;
  return size_found;
}

uint32_t psram_size(void) {
  return size_found;
}

void psram_retime(void) {
  if (size_found) {
    uint32_t irq = save_and_disable_interrupts();
    set_timing();
    restore_interrupts(irq);
  }
}
