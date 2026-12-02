set pagination off
set confirm off
break *0x80200000
continue
break sys_getpid
continue
printf "\n[LIVE BREAKPOINT] sys_getpid\n"
p current->pid
finish
break __trapret
continue
printf "\n[LIVE BREAKPOINT] __trapret before RESTORE_ALL\n"
info registers scause sepc sstatus sscratch sp a0
p *current->tf
disable 3
break *0x8000a6
continue
printf "\n[LIVE BREAKPOINT] user resumed after sret\n"
info registers pc sp a0 a1 a2 a3 a4 a5
shell sleep 25
quit
