echo printing current directory
pwd                             #print directory where mysh is being ran
echo testing two cd errors
cd meow wow                     #should do nothing (incorrect number of args)
cd this_does_not_exist          #should print error (folder doesn't exist)
sleep 2
clear
echo changing directory to /
cd /                            #go to root directory
echo printing current directory
pwd                             #should print /
echo printing directory contents
ls -l -a -t -h -r               #(verify cd actually worked) prints root directory in list form, show all files, sort by time, human readable file sizes and reverse order. (test multiple args)
sleep 2
which pwd                       #should print nothing (pwd is built in)
which meow                      #should do nothing, non-existent command
which ls                        #should print /usr/local/ls, /usr/bin/ls, /bin/ls, or unlikely but possibly /ls
die sent die command... bye     #should print arg1 arg2 arg3 and exit
