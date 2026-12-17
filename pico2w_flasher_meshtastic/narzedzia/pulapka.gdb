# pulapka.gdb - Pico2W flasher od 1.00.a (kontener pico-debugger na NAS)
# Zatrzymanie, gdy rdzen 0 utknie 1 s w przerwaniu pinow (IRQ 21, W5100S) albo przy HardFault.
# Wersja 4 (14.12): + priorytety NVIC i stan puli alarmow (hipoteza: pula pelna -> alarm_id -1 -> petla).
# W folderze musi lezec .elf TEJ SAMEJ kompilacji, ktora pracuje w Pico (1.00.a).
# Kontener dopisuje na poczatku: pagination off, logging do raportu, target extended-remote localhost:3333.
# Znacznik ZLAPANO AWARIE zaraz po zatrzymaniu - raport zostaje, nawet gdy pozniejsze polecenie sie nie uda
# (blad konczy skrypt GDB); dlatego polecenia niepewne sa na koncu.
set print pretty on
hb pulapkaIrq21
hb hfZapis
continue
echo \n================ ZLAPANO AWARIE - zatrzymanie w pulapce ================\n
info threads
echo \n--- rejestry bledu: CFSR, HFSR, DFSR, MMFAR, BFAR, AFSR (0xE000ED28..) oraz SFSR, SFAR ---\n
x/6wx 0xE000ED28
x/2wx 0xE000EDE4
thread apply all bt
info registers
x/24wx $sp
echo \n--- zapis pulapki i straznika (strazRam) ---\n
p/x strazRam
echo \n--- lwIP ---\n
p __inLWIP
p __needsIRQEN
p/x *lwipCtx
echo \n--- maska przerwan pinow w bibliotece Ethernet (stos maskowania) ---\n
p/x 'LwipEthernet.cpp'::gpioMask
p/x 'LwipEthernet.cpp'::gpioMaskStack
echo \n--- czas (TIMER0 TIMERAWL, us) i lista timerow kontekstu async (at_time) ---\n
x/wx 0x400b0028
p/x *lwipCtx->core.at_time_list
p/x *lwipCtx->core.at_time_list->next
echo \n--- lwIP: najblizszy timeout (timeouts.c) ---\n
p/x *'timeouts.c'::next_timeout
echo \n--- priorytety przerwan NVIC (bajt na IRQ: 0-3 timery TIMER0, 21 piny GPIO) ---\n
x/8wx 0xE000E400
echo \n--- pula alarmow kontekstu async (domyslna pula - pelna = petla w process_under_lock) ---\n
p *lwipCtx->alarm_pool
echo \n--- ramka wyjatku (przy HardFault: r0 r1 r2 r3 r12 lr pc xpsr) ---\n
x/8wx $r0
