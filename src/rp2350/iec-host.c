/* iec-host.c - IEC-Pins und Zeitbasis fuer das Relais (petSD2, RP2350) */
#include "hardware/gpio.h"
#include "hardware/clocks.h"
#include "hardware/pio.h"
#include "config.h"
#include "iec-host.h"

#define IEC_IN_WIN(p) ((p) >= PSD2_PIO_GPIO_BASE && (p) <= PSD2_PIO_GPIO_BASE + 31)
#if !IEC_IN_WIN(IEC_CLK_O) || !IEC_IN_WIN(IEC_DATA_O) || !IEC_IN_WIN(IEC_CLK_I) || \
    !IEC_IN_WIN(IEC_DATA_I) || !IEC_IN_WIN(IEC_ATN_I) || !IEC_IN_WIN(IEC_SRQ_I)
#  error "IEC-Pins muessen im PIO-Fenster liegen (PSD2_PIO_GPIO_BASE..+31)"
#endif
#include "ar6put.pio.h"

/* PIO1 fuer die AR6-Senderoutine (CLK_O/DATA_O); PIO0 hat ATN */
static PIO apio = pio1;
static uint asm_sm;
bool iec_pio_mode;
/* 64-Bit-Maske zur Laufzeit bauen: als Konstante laedt GCC sie per
   vldr d7, das picoem (nur Single-Precision-FPU) nicht kennt */
static volatile uint32_t pio_mask_lo = IEC_LO(IEC_CLK_O) | IEC_LO(IEC_DATA_O);
static volatile uint32_t pio_mask_hi = IEC_HI(IEC_CLK_O) | IEC_HI(IEC_DATA_O);
static uint64_t pio_mask(void) { return ((uint64_t)pio_mask_hi << 32) | pio_mask_lo; }

uint32_t iec_cyc_per_us;

/* Fast Serial empfangen (Burst, 1571/1581): eigene SM auf PIO1, zur Laufzeit
   gebaut, weil SRQ_I je nach Platine vor oder hinter DATA_I liegt.
   Leitung (C128-Schaltplan, wie 1571/1581): SRQ = CNT der 6526, Ruhe high,
   das Bit gilt bei steigender SRQ-Flanke, MSB zuerst, DATA high = 1.
   Die Eingaenge (74LVC14A) sind invertiert: Pin low = Leitung high. */
static uint fs_sm, fs_off;
static uint16_t fs_ins[3];
static const struct pio_program fs_prog = { .instructions = fs_ins, .length = 3, .origin = -1 };

void iec_host_init(void) {
  static const uint8_t ins[]  = { IEC_CLK_I, IEC_DATA_I, IEC_ATN_I, IEC_SRQ_I };
  static const uint8_t outs[] = { IEC_CLK_O, IEC_DATA_O, IEC_ATN_O, IEC_SRQ_O, IEC_RESET_O };
  for (uint i = 0; i < sizeof ins; i++) {
    gpio_init(ins[i]);                    /* Eingaenge vom Eingangspuffer */
  }
  for (uint i = 0; i < sizeof outs; i++) {
    gpio_init(outs[i]);
    gpio_put(outs[i], 1);                 /* high = Leitung frei (74xx07) */
    gpio_set_dir(outs[i], GPIO_OUT);
  }
  /* DWT-Zykluszaehler einschalten: DEMCR.TRCENA, DWT_CTRL.CYCCNTENA */
  *(volatile uint32_t *)0xE000EDFCu |= 1u << 24;
  *(volatile uint32_t *)0xE0001000u |= 1u;
  iec_cyc_per_us = clock_get_hz(clk_sys) / 1000000u;

  pio_set_gpio_base(apio, PSD2_PIO_GPIO_BASE);
  uint off = pio_add_program(apio, &ar6put_program);
  asm_sm = pio_claim_unused_sm(apio, true);
  pio_sm_config c = ar6put_program_get_default_config(off);
  sm_config_set_out_pins(&c, IEC_CLK_O, 2);
  sm_config_set_out_shift(&c, true, false, 32);     /* LSB zuerst, kein Autopull */
  sm_config_set_clkdiv(&c, (float)clock_get_hz(clk_sys) / 1000000.0f);
  pio_sm_init(apio, asm_sm, off, &c);
  pio_sm_set_enabled(apio, asm_sm, true);

  uint srq = (uint)(IEC_SRQ_I - IEC_DATA_I) & 31u;   /* relativ zu in_base */
  fs_ins[0] = pio_encode_wait_pin(true, srq);         /* Pin high: SRQ-Leitung low */
  fs_ins[1] = pio_encode_wait_pin(false, srq);        /* Leitung steigt: Bit gilt */
  fs_ins[2] = pio_encode_in(pio_pins, 1);             /* DATA_I, 1 = Leitung low */
  fs_off = pio_add_program(apio, &fs_prog);
  fs_sm = pio_claim_unused_sm(apio, true);
  pio_sm_config f = pio_get_default_sm_config();
  sm_config_set_wrap(&f, fs_off, fs_off + 2);
  sm_config_set_in_pins(&f, IEC_DATA_I);
  sm_config_set_in_shift(&f, false, true, 8);         /* MSB zuerst, Autopush nach 8 */
  sm_config_set_fifo_join(&f, PIO_FIFO_JOIN_RX);
  pio_sm_init(apio, fs_sm, fs_off, &f);               /* laeuft erst mit iec_fs_rx_start */
}

/* Burst-Empfang einschalten; vorher Angefangenes verwerfen */
void iec_fs_rx_start(void) {
  pio_sm_set_enabled(apio, fs_sm, false);
  pio_sm_clear_fifos(apio, fs_sm);
  pio_sm_restart(apio, fs_sm);
  pio_sm_exec(apio, fs_sm, pio_encode_jmp(fs_off));
  pio_sm_set_enabled(apio, fs_sm, true);
}

void iec_fs_rx_stop(void) {
  pio_sm_set_enabled(apio, fs_sm, false);
}

/* ein Byte vom Laufwerk; -1 nach timeout_us ohne Byte */
int __not_in_flash_func(iec_fs_rx_get)(unsigned timeout_us) {
  uint64_t dl = iec_now() + (uint64_t)timeout_us * iec_cyc_per_us;
  while (pio_sm_is_rx_fifo_empty(apio, fs_sm)) {
    if (iec_now() >= dl)
      return -1;
  }
  return (int)(~pio_sm_get(apio, fs_sm) & 0xffu);     /* Pin 1 = Leitung low = Bit 0 */
}

/* Leitungen an die PIO uebergeben; levels: Bit 0 CLK, Bit 1 DATA, 1 = frei */
void iec_pio_begin(uint32_t levels) {
  uint64_t mask = pio_mask();
  pio_sm_set_pins_with_mask64(apio, asm_sm, (uint64_t)(levels & 3u) << IEC_CLK_O, mask);
  pio_sm_set_pindirs_with_mask64(apio, asm_sm, mask, mask);
  gpio_set_function(IEC_CLK_O, GPIO_FUNC_PIO1);
  gpio_set_function(IEC_DATA_O, GPIO_FUNC_PIO1);
  iec_pio_mode = true;
}

/* zurueck an den SIO; die SIO-Ausgaenge muessen vorher stimmen */
void iec_pio_end(void) {
  uint64_t mask = pio_mask();
  gpio_set_function(IEC_CLK_O, GPIO_FUNC_SIO);
  gpio_set_function(IEC_DATA_O, GPIO_FUNC_SIO);
  pio_sm_set_pindirs_with_mask64(apio, asm_sm, 0, mask);
  iec_pio_mode = false;
}

/* ein Byte senden (Wort mit 6 Zustaenden) und auf das Ende warten */
void __not_in_flash_func(iec_pio_put)(uint32_t word) {
  pio_sm_put(apio, asm_sm, word);
  while (pio_sm_is_rx_fifo_empty(apio, asm_sm))
    ;
  (void)pio_sm_get(apio, asm_sm);
}
