# pulapka.gdb - Pico2W flasher od 1.00.a (kontener pico-debugger na NAS)
# Zatrzymanie przy HardFault
# albo (od 1.02.h) gdy rdzen 1 (host USB) stoi 3 s - pulapkaC1, przed resetem kontrolera USB.
# Wersja 5 (22.12, Pico 1.05.b): bez pulapkaIrq21 (pulapka IRQ 21 usunieta z programu). Wersja 4: priorytety NVIC, pula alarmow.
# W folderze musi lezec .elf TEJ SAMEJ kompilacji, ktora pracuje w Pico (od 1.02.h - pulapkaC1 nie ma w starszych).
# Kontener dopisuje na poczatku: pagination off, logging do raportu, target extended-remote localhost:3333.
# Znacznik ZLAPANO AWARIE zaraz po zatrzymaniu - raport zostaje, nawet gdy pozniejsze polecenie sie nie uda
# (blad konczy skrypt GDB); dlatego polecenia niepewne sa na koncu.
set print pretty on
hb hfZapis
hb pulapkaC1
continue
echo \n================ ZLAPANO AWARIE - zatrzymanie w pulapce ================\n
info threads
echo \n--- rejestry bledu: CFSR, HFSR, DFSR, MMFAR, BFAR, AFSR (0xE000ED28..) oraz SFSR, SFAR ---\n
x/6wx 0xE000ED28
x/2wx 0xE000EDE4
thread apply all bt
info registers
x/24wx $sp
echo \n--- rdzen 1: ostatni slad (crumb, watchdog scratch0), bicie, flagi USB ---\n
x/wx 0x400d800c
p core1Beat
p heltecMounted
p usbRatunek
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
