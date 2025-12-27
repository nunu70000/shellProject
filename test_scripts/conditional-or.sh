echo meow                       #command which should run
or die please                   #tests conditional or (unsuccessful case, program should stay open)

meow                            #non-existent command
or die please                   #tests conditional or (also the die command and an argument for it) (successful case, program should close)
