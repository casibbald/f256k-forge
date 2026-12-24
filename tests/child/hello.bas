10 cls
20 input "Your name? "; name$
30 for i = 1 to 5
40   greet(name$)
50 next
60 end
70 '
80 proc greet(who$)
90   ' say hello
100   print "Hello, "; who$
110 endproc
