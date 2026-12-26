; DEMO - sample program for MyEDIT
(DEFINE LIMIT 10)

(DEFUN FACT (N)
  (COND ((= N 0) 1)
        (T (* N (FACT (- N 1))))))

(DEFUN COUNT (N ACC) ; tail call
  (IF (= N 0) ACC
    (COUNT (- N 1) (+ ACC 1))))

(PRINT "factorial of 5; should be 120")
(PRINT (FACT 5))
(PRINT (COUNT LIMIT 0))
(PRINT '(1/2 -3 4.5 "text"))

(DEFUN HANOI (N A B C)
  (COND ((= N 0) 'DONE)
        (T (PROGN
             (HANOI (- N 1) A C B)
             (PRINT (LIST A 'TO B))
             (HANOI (- N 1) C B A)))))

(HANOI 3 'LEFT 'RIGHT 'CENTRE)
