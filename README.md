Sleeping Teaching Assistant

Overview

The Sleeping Teaching Assistant is a Operating Systems synchronization project implemented in C using POSIX threads, mutex locks, and semaphores.

The project demonstrates the classic Sleeping Teaching Assistant problem, where a Teaching Assistant (TA) helps students one at a time while managing a limited number of waiting chairs.

When no students are waiting, the TA goes to sleep. When a student arrives, the TA wakes up and provides assistance. If all waiting chairs are occupied, incoming students leave and return after a short delay.

Objectives

- Understand process and thread synchronization.
- Implement thread communication using semaphores.
- Demonstrate mutual exclusion using mutex locks.
- Manage a shared waiting queue.
- Handle multiple student threads concurrently.
- Understand the concept of race conditions and synchronization.

Technologies Used

- Programming Language: C
- Operating System Concepts: Thread Synchronization and Concurrency
- Libraries: POSIX Threads (Pthreads), Semaphores
- Synchronization Mechanisms: Mutex Locks and Semaphores
- Data Structure: Circular Queue

Key Features

- Simulates one Teaching Assistant and five students.
- Provides three waiting chairs.
- Uses a circular queue to manage waiting students.
- The TA sleeps when no students are waiting.
- Students wake up the TA when they enter the waiting queue.
- Students retry after a delay if all waiting chairs are occupied.
- The TA assists students one at a time.
- Uses individual semaphores to coordinate student assistance.
- Displays real-time simulation messages in the terminal.

How It Works

1. The Teaching Assistant starts and waits for students.
2. Students arrive at different time intervals.
3. If a waiting chair is available, the student joins the queue.
4. If all chairs are occupied, the student leaves temporarily and retries later.
5. The TA wakes up when a student enters the waiting queue.
6. The TA selects the next student and provides assistance.
7. After completing the assistance, the TA signals the student to leave.
8. The process continues until all students receive assistance.

Synchronization Mechanisms

Mechanism| Purpose
Pthreads| Creates concurrent student and TA threads.
Mutex| Protects the shared waiting queue.
Semaphores| Coordinates student arrivals, TA calls, and completion of assistance.
Circular Queue| Maintains the order of waiting students.

Project Configuration

Parameter| Value
Number of Students| 5
Waiting Chairs| 3
Assistance Duration| 1200 ms
Retry Delay| 500 ms

How to Compile and Run

1. Clone the Repository

git clone <your-repository-url>

2. Navigate to the Project Directory

cd Sleeping-Teaching-Assistant

3. Compile the Program

gcc main.c -o sleeping_ta -pthread

4. Execute the Program

./sleeping_ta

Note: A POSIX-compatible environment such as Linux or WSL is recommended.

Expected Output

[TA] Teaching Assistant is ready for office hours.
[TA] No students waiting. TA is sleeping...
[Student 01] Arrived at the TA's office.
[Student 01] Sat in waiting room.
[TA] Calling Student 01.
[TA] Helping Student 01...
[Student 01] Entered the TA's office.
[TA] Finished helping Student 01.
[Student 01] Got help and left the office.

========== SIMULATION SUMMARY ==========
Total students         : 5
Waiting room chairs    : 3
Status                 : Completed
=========================================

Note: The actual output and execution order may vary depending on thread scheduling.

Learning Outcomes

This project provides practical experience with multithreading, synchronization, mutual exclusion, semaphores, and concurrent resource management. It demonstrates how operating systems coordinate multiple threads while preventing conflicts when accessing shared resources.

Conclusion

The Sleeping Teaching Assistant project provides a practical implementation of a classical Operating Systems synchronization problem. By combining POSIX threads, mutex locks, semaphores, and circular queues, it demonstrates how concurrent activities can be coordinated efficiently in a shared environment.

---

Project Category: Operating Systems
Language: C
Concept: Process and Thread Synchronization
