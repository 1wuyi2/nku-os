set pagination off
set confirm off
break *0x80200000
continue
break *0x8000a2 if $a0 == 18
continue
printf "\n=== user ecall ===\n"
info registers pc sp a0 a1 a2 a3 a4 a5
break __alltraps
continue
printf "\n=== alltraps before SAVE_ALL ===\n"
info registers pc scause sepc sstatus sscratch sp a0 a1 a2 a3 a4 a5
break exception_handler
continue
printf "\n=== exception handler after SAVE_ALL ===\n"
info registers pc scause sepc sstatus sscratch sp a0 a1 a2 a3 a4 a5
p *current->tf
break sys_getpid
continue
printf "\n=== sys_getpid entry ===\n"
info registers pc scause sepc sstatus sscratch sp a0 a1 a2 a3 a4 a5
p current->pid
p *current->tf
x/i (current->tf->epc - 4)
finish
printf "\n=== sys_getpid handler return ===\n"
info registers pc a0
break __trapret
continue
printf "\n=== trap return ===\n"
info registers pc scause sepc sstatus sscratch sp a0 a1 a2 a3 a4 a5
p *current->tf
x/8i $pc
break *0x8000a6
continue
printf "\n=== user resumed ===\n"
info registers pc scause sepc sstatus sscratch sp a0 a1 a2 a3 a4 a5
quit
