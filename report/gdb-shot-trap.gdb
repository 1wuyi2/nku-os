set pagination off
set confirm off
break *0x80200000
continue
break *0x8000a2 if $a0 == 18
continue
break __alltraps
continue
printf "\n[LIVE BREAKPOINT] __alltraps before SAVE_ALL\n"
info registers scause sepc sstatus sscratch sp a0
break exception_handler
continue
printf "\n[LIVE BREAKPOINT] TrapFrame after SAVE_ALL\n"
info registers scause sepc sstatus sscratch sp a0
p *current->tf
shell sleep 25
quit
