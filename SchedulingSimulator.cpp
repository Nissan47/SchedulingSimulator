#include <iostream>
#include <queue>
#include <vector>
#include <cstdlib>
#include <cmath>
#include <iomanip>
#include <sstream>
using namespace std;


const int TOTAL_COMPLETED = 10000;

enum EventType { ARRIVAL, DEPARTURE};

struct CPU {
    bool busy = false;
    double busy_time = 0.0;
};

struct Event {
    double time;
    EventType type;  //Arrival or departure
    int ProcessID;
    int cpu_id;
    double arrival;
    double service;
};

struct EventComparator {
    bool operator()(Event const &a, Event const &b) const {
        return a.time > b.time;
    }    
};

struct Process {
    int ProcessID;
    double arrival;
    double service;

};

double lambda, avgService;
int scenario, numCPUs;

priority_queue<Event, vector<Event>, EventComparator> events;
vector< queue<Process> > perCPUqueues;
queue<Process> sharedQueue;
vector<CPU> cpus;

int currentQueueLength = 0;
double clockTime = 0.0, lastEventTime = 0.0;
double areaQueue = 0.0;
int completed = 0;
double totalTAT = 0.0;
int nextProcessid = 1;

double ExponentRand(double rate) {
    double u = (rand()+1.0) / (RAND_MAX + 1.0);
    return -log(u)/ rate;
}

void tryDispatch(int cid) {
    if (!cpus[cid].busy) {
        Process p;
        if (scenario == 1) {
            if (perCPUqueues[cid].empty()) return;
            p = perCPUqueues[cid].front(); perCPUqueues[cid].pop();

        } else {
            if (sharedQueue.empty()) return;
            p = sharedQueue.front(); sharedQueue.pop();
        }
        cpus[cid].busy = true;
        cpus[cid].busy_time += p.service;
        double depT = clockTime + p.service;
        events.push({depT, DEPARTURE, p.ProcessID, cid, p.arrival, 0.0});
    }
}

int totalPending() {
    if (scenario == 1) {
        int sum = 0;
        for (auto &q: perCPUqueues) sum += q.size();
        return sum;
    } else {
        return sharedQueue.size();
    }
}

void handleArrival(const Event &e) {
    Process p{ e.ProcessID, e.arrival, e.service};
    if (scenario == 1) {
        int cid = rand() % numCPUs;
        perCPUqueues[cid].push(p);
    } else {
        sharedQueue.push(p);
    }
    currentQueueLength = totalPending();

    if (scenario == 1) tryDispatch(rand() % numCPUs);
    else for (int i = 0; i < numCPUs; i++) tryDispatch(i);

    double at = clockTime + ExponentRand(lambda);
    events.push({at, ARRIVAL, nextProcessid++, -1, at, ExponentRand(1.0/avgService)});

}


void handleDeparture(const Event &e) {

    double tat = e.time - e.arrival;
    totalTAT += tat;
    completed++;

    cpus[e.cpu_id].busy = false;

    tryDispatch(e.cpu_id);
    currentQueueLength = totalPending();
}





int main(int argc, char *argv[]) {
   if (argc != 5) {
    cerr << "Usage: " << argv[0] << " <lambda> <avgService> <scenario> <numCPUs>\n";
    return 1;
   }

   srand(time(NULL));
   { istringstream a(argv[1]), b(argv[2]), c(argv[3]), d(argv[4]);
    a>> lambda; b>>avgService; c>>scenario; d>>numCPUs; }

    cpus.resize(numCPUs);
    perCPUqueues.resize(numCPUs);

    double t0 = ExponentRand(lambda);
    events.push({t0, ARRIVAL, nextProcessid++, -1, t0, ExponentRand(1.0/avgService)});
    
    while (completed < TOTAL_COMPLETED && !events.empty()) {
        Event ev = events.top(); events.pop();
        double dt = ev.time - lastEventTime;
        areaQueue += currentQueueLength * dt;
        clockTime = ev.time;
        lastEventTime = clockTime;

        if (ev.type == ARRIVAL)  handleArrival(ev);
        else  handleDeparture(ev);
    }
    double avgTAT = totalTAT / completed;
    double throughput = completed / clockTime;
    double avgQ = areaQueue / clockTime;
    double utilSum = 0;
    for (auto &cpu: cpus) utilSum += cpu.busy_time;
    double avgUtil = utilSum / (numCPUs * clockTime);

    cout<<fixed<<setprecision(3);
    cout<<"Completed="<<completed
        <<", Time="<<clockTime
        <<"\nAverage Turnaround  = "<<avgTAT
        <<"\nThroughput           = "<<throughput
        <<"\nAverage Queue Length = "<<avgQ
        <<"\nAverage CPU Util     = "<<avgUtil*100<<"%\n";
        return 0;

    }
