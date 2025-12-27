echo testing input/output redirection
and echo good morning or night > testfile.txt           #should print good morning or night to a file testfile.txt (test output redirect)
and echo Next line should be "good morning or night"
and cat < testfile.txt                              #should print testfile.txt to the terminal (test input redirect)
and echo Next line should be "good morning or night"
and cat < testfile.txt > new_testfile.txt           #should print testfile.txt to new_testfile.txt (test both redirects)
and cat < new_testfile.txt                          #should print new_testfile.txt to the terminal
and #wildcard                                       #should do nothing (it is a comment)
and ls *.c                                          #should print all files in the folder ending with .c (wildcard contains test)
and ls command*                                     #should print all files in the folder starting with command (wildcard begins with test)
and ls /* ./*                                       #tests multiple arguments with wildcard. Prints the contents of / and those of the cwd
and echo Next line should show .c files
and ls *.c > testfile.txt                           #prints all files in the folder ending with .c to testfile.txt (truncates the file)
and cat testfile.txt
and rm testfile.txt
and rm new_testfile.txt
clear
or echo this shouldnt be printed
and echo -e banana\napple\ncherry | sort            #pipe testing
and echo below this should be 4
and echo "this is a test" | wc -w                   #pipe testing continue
and echo piping with non-existent program
and non_existent_program | wc -w                    #first program doesn't exist.
or echo "hello" | non_existent_program              #second program doesn't exist
