#include <iostream>
#include <vector>
#include <random>
#include <iomanip>
#include <algorithm>
#include <queue>


// Опис одного процесу
struct Process {
    int id;             // ID процесу
    int arrivalTime;    // час прибуття процесу
    int burstTime;      // необхідний процесорний час (тривалість виконання)
    int priority;       // менше значення = вищий пріоритет (прийняте припущення)

    // Поля для результатів симуляції
    int remainingTime;   // залишковий час виконання (для Round Robin)
    int startTime;       // час початку виконання
    int finishTime;      // час завершення
    int waitingTime;     // час очікування
    int turnaroundTime;  // час обороту (finishTime - arrivalTime)
};

// Генерація випадкових процесів 
std::vector<Process> generateProcesses(int count) {
    std::vector<Process> processes;
    processes.reserve(count);

    // генератори випадкових чисел
    std::random_device rd;
    std::mt19937 gen(rd());

    std::uniform_int_distribution<int> arrivalDist(0, 10);  // час прибуття [0..10]
    std::uniform_int_distribution<int> burstDist(1, 10);    // тривалість виконання [1..10]
    std::uniform_int_distribution<int> prioDist(1, 5);      // пріоритет [1..5]

    for (int i = 0; i < count; ++i) {
        Process p;
        p.id = i + 1;
        p.arrivalTime = arrivalDist(gen);
        p.burstTime = burstDist(gen);
        p.priority = prioDist(gen);

        p.remainingTime = p.burstTime;
        p.startTime = -1;
        p.finishTime = -1;
        p.waitingTime = 0;
        p.turnaroundTime = 0;

        processes.push_back(p);
    }

    return processes;
}

//  Службова функція: вивід списку процесів 
void printProcesses(const std::vector<Process>& processes) {
    std::cout << "Generated processes:\n";
    std::cout << std::left
        << std::setw(5) << "ID"
        << std::setw(10) << "Arrival"
        << std::setw(10) << "Burst"
        << std::setw(10) << "Priority"
        << "\n";

    for (const auto& p : processes) {
        std::cout << std::left
            << std::setw(5) << p.id
            << std::setw(10) << p.arrivalTime
            << std::setw(10) << p.burstTime
            << std::setw(10) << p.priority
            << "\n";
    }
    std::cout << "----------------------------------------\n";
}

//  Реалізація FCFS (First-Come-First-Served) 
void simulateFCFS(std::vector<Process> processes) {
    // сортування за часом прибуття (якщо однаковий — за ID)
    std::sort(processes.begin(), processes.end(),
        [](const Process& a, const Process& b) {
            if (a.arrivalTime == b.arrivalTime)
                return a.id < b.id;
            return a.arrivalTime < b.arrivalTime;
        });

    int currentTime = 0;
    double totalWaiting = 0.0;
    double totalTurnaround = 0.0;

    std::cout << "\n=== FCFS Scheduling ===\n";
    std::cout << std::left
        << std::setw(5) << "ID"
        << std::setw(10) << "Arrive"
        << std::setw(10) << "Burst"
        << std::setw(10) << "Start"
        << std::setw(10) << "Finish"
        << std::setw(12) << "Waiting"
        << std::setw(12) << "Turnaround"
        << "\n";

    for (auto& p : processes) {
        if (currentTime < p.arrivalTime)
            currentTime = p.arrivalTime;  // процесор був простоюючим до приходу процесу

        p.startTime = currentTime;                       // час старту
        p.finishTime = currentTime + p.burstTime;        // час завершення
        p.waitingTime = p.startTime - p.arrivalTime;     // час очікування
        p.turnaroundTime = p.finishTime - p.arrivalTime; // час обороту

        currentTime = p.finishTime;

        totalWaiting += p.waitingTime;
        totalTurnaround += p.turnaroundTime;

        std::cout << std::left
            << std::setw(5) << p.id
            << std::setw(10) << p.arrivalTime
            << std::setw(10) << p.burstTime
            << std::setw(10) << p.startTime
            << std::setw(10) << p.finishTime
            << std::setw(12) << p.waitingTime
            << std::setw(12) << p.turnaroundTime
            << "\n";
    }

    int n = static_cast<int>(processes.size());
    std::cout << "-----------------------------------------------\n";
    std::cout << "Average waiting time:    " << (totalWaiting / n) << "\n";
    std::cout << "Average turnaround time: " << (totalTurnaround / n) << "\n\n";
}

void simulateRoundRobin(std::vector<Process> processes, int quantum) {
    if (quantum <= 0) {
        std::cout << "Invalid quantum.\n";
        return;
    }

    int n = static_cast<int>(processes.size());
    if (n == 0) return;

    // Скидаємо поля, пов’язані з симуляцією
    for (auto& p : processes) {
        p.remainingTime = p.burstTime;
        p.startTime = -1;
        p.finishTime = -1;
        p.waitingTime = 0;
        p.turnaroundTime = 0;
    }

    std::cout << "\n=== Round Robin Scheduling ===\n";
    std::cout << "Time quantum = " << quantum << "\n";

    int currentTime = 0;
    int completed = 0;

    std::queue<int> readyQueue;            // індекси процесів у черзі готовності
    std::vector<bool> inQueue(n, false);   // чи перебуває процес у черзі
    std::vector<bool> finished(n, false);  // чи завершився процес

    // Допоміжна функція: додати всі процеси, що вже прибули до часу time
    auto addArrived = [&](int time) {
        for (int i = 0; i < n; ++i) {
            if (!finished[i] && !inQueue[i] && processes[i].arrivalTime <= time) {
                readyQueue.push(i);
                inQueue[i] = true;
            }
        }
        };

    // Починаємо з процесу, який прибув найраніше
    int firstIndex = 0;
    int earliestArrival = processes[0].arrivalTime;
    for (int i = 1; i < n; ++i) {
        if (processes[i].arrivalTime < earliestArrival) {
            earliestArrival = processes[i].arrivalTime;
            firstIndex = i;
        }
    }
    currentTime = earliestArrival;
    readyQueue.push(firstIndex);
    inQueue[firstIndex] = true;

    double totalWaiting = 0.0;
    double totalTurnaround = 0.0;

    std::cout << "\nExecution log (time slices):\n";

    while (completed < n) {
        if (readyQueue.empty()) {
            // Немає готових процесів — переходимо до наступного за часом прибуття
            int nextIndex = -1;
            int nextArrival = INT_MAX;
            for (int i = 0; i < n; ++i) {
                if (!finished[i] && processes[i].arrivalTime < nextArrival) {
                    nextArrival = processes[i].arrivalTime;
                    nextIndex = i;
                }
            }
            if (nextIndex == -1) break; // більше немає процесів (теоретично не повинно статись)
            currentTime = nextArrival;
            readyQueue.push(nextIndex);
            inQueue[nextIndex] = true;
        }

        int idx = readyQueue.front();
        readyQueue.pop();
        inQueue[idx] = false;

        Process& p = processes[idx];

        // Якщо процес уперше отримує процесор
        if (p.startTime == -1) {
            p.startTime = currentTime;
        }

        int runTime = std::min(quantum, p.remainingTime);
        int startSlice = currentTime;
        currentTime += runTime;
        p.remainingTime -= runTime;

        std::cout << "t=" << startSlice << " .. " << currentTime
            << " | P" << p.id
            << " ran for " << runTime
            << ", remaining = " << p.remainingTime << "\n";

        // За цей час могли прибути нові процеси
        addArrived(currentTime);

        if (p.remainingTime == 0) {
            finished[idx] = true;
            p.finishTime = currentTime;
            p.turnaroundTime = p.finishTime - p.arrivalTime;
            p.waitingTime = p.turnaroundTime - p.burstTime;

            totalWaiting += p.waitingTime;
            totalTurnaround += p.turnaroundTime;
            completed++;
        }
        else {
            // Якщо процес ще не завершився — повертаємо його в чергу
            readyQueue.push(idx);
            inQueue[idx] = true;
        }
    }

    // Виведення фінальної таблиці
    std::cout << "\nResult table (Round Robin):\n";
    std::cout << std::left
        << std::setw(5) << "ID"
        << std::setw(10) << "Arrive"
        << std::setw(10) << "Burst"
        << std::setw(10) << "Start"
        << std::setw(10) << "Finish"
        << std::setw(12) << "Waiting"
        << std::setw(12) << "Turnaround"
        << "\n";

    for (const auto& p : processes) {
        std::cout << std::left
            << std::setw(5) << p.id
            << std::setw(10) << p.arrivalTime
            << std::setw(10) << p.burstTime
            << std::setw(10) << p.startTime
            << std::setw(10) << p.finishTime
            << std::setw(12) << p.waitingTime
            << std::setw(12) << p.turnaroundTime
            << "\n";
    }

    std::cout << "-----------------------------------------------\n";
    std::cout << "Average waiting time:    " << (totalWaiting / n) << "\n";
    std::cout << "Average turnaround time: " << (totalTurnaround / n) << "\n\n";
}


void simulatePriority(std::vector<Process> processes) {
    int n = static_cast<int>(processes.size());

    //     Скидання полів, пов’язаних із симуляцією
    for (auto& p : processes) {
        p.remainingTime = p.burstTime;
        p.startTime = -1;
        p.finishTime = -1;
        p.waitingTime = 0;
        p.turnaroundTime = 0;
    }

    std::cout << "\n=== Priority Scheduling (Non-preemptive) ===\n";

    int currentTime = 0;
    int completed = 0;

    double totalWaiting = 0.0;
    double totalTurnaround = 0.0;

    std::vector<bool> done(n, false);

    while (completed < n) {
        int best = -1;
        int bestPriority = INT_MAX;

        // Знаходимо процес із найвищим пріоритетом, доступний у currentTime
        for (int i = 0; i < n; ++i) {
            if (!done[i] && processes[i].arrivalTime <= currentTime) {
                if (processes[i].priority < bestPriority) {
                    bestPriority = processes[i].priority;
                    best = i;
                }
            }
        }

        // Якщо жоден процес ще не доступний — перейти до найближчого часу надходження
        if (best == -1) {
            int nextArrival = INT_MAX;
            for (int i = 0; i < n; ++i) {
                if (!done[i] && processes[i].arrivalTime < nextArrival) {
                    nextArrival = processes[i].arrivalTime;
                }
            }
            currentTime = nextArrival;
            continue;
        }

        Process& p = processes[best];

        p.startTime = currentTime;
        p.finishTime = currentTime + p.burstTime;
        p.waitingTime = p.startTime - p.arrivalTime;
        p.turnaroundTime = p.finishTime - p.arrivalTime;

        currentTime = p.finishTime;
        done[best] = true;
        completed++;

        totalWaiting += p.waitingTime;
        totalTurnaround += p.turnaroundTime;
    }

    // Підсумкова таблиця
    std::cout << "\nResult table (Priority Scheduling):\n";
    std::cout << std::left
        << std::setw(5) << "ID"
        << std::setw(10) << "Arrive"
        << std::setw(10) << "Burst"
        << std::setw(10) << "Prio"
        << std::setw(10) << "Start"
        << std::setw(10) << "Finish"
        << std::setw(12) << "Waiting"
        << std::setw(12) << "Turnaround"
        << "\n";

    for (const auto& p : processes) {
        std::cout << std::left
            << std::setw(5) << p.id
            << std::setw(10) << p.arrivalTime
            << std::setw(10) << p.burstTime
            << std::setw(10) << p.priority
            << std::setw(10) << p.startTime
            << std::setw(10) << p.finishTime
            << std::setw(12) << p.waitingTime
            << std::setw(12) << p.turnaroundTime
            << "\n";
    }

    std::cout << "-----------------------------------------------\n";
    std::cout << "Average waiting time:    " << (totalWaiting / n) << "\n";
    std::cout << "Average turnaround time: " << (totalTurnaround / n) << "\n\n";
}

// ------------------------------ MAIN ------------------------------
int main() {
    int n;
    std::cout << "Enter number of processes: ";
    std::cin >> n;

    if (n <= 0) {
        std::cout << "Invalid number.\n";
        return 0;
    }

    auto processes = generateProcesses(n);
    printProcesses(processes);

    while (true) {
        std::cout << "\nChoose algorithm:\n";
        std::cout << "1 - FCFS (First-Come-First-Served)\n";
        std::cout << "2 - Round Robin\n";
        std::cout << "3 - Priority Scheduling\n";
        std::cout << "0 - Exit\n";
        std::cout << "Your choice: ";

        int choice;
        std::cin >> choice;

        if (!std::cin) {
            std::cout << "Input error. Exiting.\n";
            break;
        }

        if (choice == 0) {
            break;
        }
        else if (choice == 1) {
            simulateFCFS(processes);
        }
        else if (choice == 2) {
            int q;
            std::cout << "Enter time quantum: ";
            std::cin >> q;
            if (q > 0)
                simulateRoundRobin(processes, q);
            else
                std::cout << "Invalid quantum.\n";
        }
        else if (choice == 3) {
            simulatePriority(processes);
        }
        else {
            std::cout << "Invalid choice.\n";
        }
    }

    return 0;
}

