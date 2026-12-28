#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
# SPDX-License-Identifier: MIT
#
# As badge_script.py, for Pinball Illusions: its four tables for 36 seconds each,
# half of it scrolling and half of it as a whole. For a card with Fantasies, and
# settings with the scrolling view: a TEST=1 build has them.
#   tools/badge_script_illusions.py > script.txt
import random
r=random.Random(5); ev=[(500,'key E04B')]; t=900
for i in range(4):
    if i: ev.append((t,'key E050')); t+=300
    ev.append((t,'key 1C')); t+=9000      # the table loads
    ev.append((t,'key 3B')); t+=2500
    end=t+36000; mid=t+18000; x=t
    for a in range(t,end-2000,4000): ev+=[(a,'down E050'),(a+1300,'up E050')]
    while x<end:
        k=r.choice(['2A','36']); ev+=[(x,'down '+k),(x+90,'up '+k)]; x+=r.randrange(150,420)
    ev.append((mid,'key 0F')); 
    if i==3: ev.append((end-3000,'key 32'))
    ev+=[(end-1000,'key 0F'),(end-800,'key 0F'),(end+500,'down 01'),(end+2000,'up 01')]; t=end+3000
ev+=[(t,'end')]
for a,b in sorted(ev,key=lambda x:x[0]): print(a,b)
