GitHub Repo: OS Assignment – Assignment 1
Q1: Fork, Pipe, and Process Synchronization
<img width="1104" height="547" alt="AssnOutput" src="https://github.com/user-attachments/assets/a88a1a34-ae75-4e1e-bd76-9ebb5999d41f" />


Input  n = 4

Integer array: {3, 15, 4, 6, 7, 17, 9, 2}

The program iteratively selects a random unvisited number, sends it to a child process using an unnamed pipe, and synchronizes execution using sleep() and wait(). The loop terminates once all numbers are processed.

Iteration-wise Execution

Iteration 1:
Parent selects 9, sends it to child; child prints factors 1 3 9. Parent sleeps 9 % 4 = 1 second and waits.

Iteration 2:
Parent selects 6; child prints factors 1 2 3 6. Parent sleeps 2 seconds and synchronizes using wait().

Iteration 3:
Parent selects 3; child prints factors 1 3. Parent sleeps 3 seconds.

Iteration 4:
Parent selects 2; child prints factors 1 2. Parent sleeps 2 seconds.

Iteration 5:
Parent selects 17; child prints factors 1 17. Parent sleeps 1 second.

Iteration 6:
Parent selects 7; child prints factors 1 7. Parent sleeps 3 seconds.

Iteration 7:
Parent selects 15; child prints factors 1 3 5 15. Parent sleeps 3 seconds.

Iteration 8 (Final):
Parent selects 4; child prints factors 1 2 4. All elements are now visited.
