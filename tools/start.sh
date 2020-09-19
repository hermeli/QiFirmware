#!/bin/bash

# stop previous started background processes
# sudo killall python

# start as background process. redirect to output
nohup python ./writetofile2.py >stdout.txt &

ps aux | grep python
