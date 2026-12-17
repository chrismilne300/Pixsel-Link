# Lab58 — startup progress and break packet evidence

Lab56 clock-first variant returned phase 6 and App cpu up; stock stalled phase 0. Next abort: esp_timer_impl_update_apb_freq esp_timer_impl_lac.c:227, APB frequency divisibility assertion; reported CPU frequency 13000000 Hz. Lab58 captures effective SDK clock configuration without bypassing assertion. Lab57 break trace fails at length nibble: expected 2, actual port1 U+D high (3), so inspect packet encoding before changing expectations. Lab54 remains accepted emulator diagnostic. No production firmware or physical hardware claim.
