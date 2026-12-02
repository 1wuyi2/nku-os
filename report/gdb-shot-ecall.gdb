set pagination off
set confirm off
break *0x80200000
continue
break *0x8000a2 if $a0 == 18
continue
printf "\n[LIVE BREAKPOINT] user getpid() ecall\n"
x/i $pc
info registers pc sp a0 a1 a2 a3 a4 a5
shell sleep 25
quit
