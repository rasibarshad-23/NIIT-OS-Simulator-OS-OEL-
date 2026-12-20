
#include <algorithm>
#include <array>
#include <cerrno>
#include <chrono>
#include <climits>
#include <condition_variable>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <mutex>
#include <numeric>
#include <pthread.h>
#include <queue>
#include <semaphore.h>
#include <sstream>
#include <string>
#include <sys/types.h>
#include <sys/wait.h>
#include <thread>
#include <unistd.h>
#include <vector>

using namespace std;

struct PCB {
    string pid;
    int arrival{}, burst{}, priority{}, memory{}, track{};
    int remaining{}, completion{}, turnaround{}, waiting{};
    string state{"NEW"};
};

struct InputData {
    vector<PCB> jobs;
    vector<int> holes;
    array<int,3> bankerAvailable{};
    int quantum{3};
    vector<array<int,4>> bankerRequests;
    vector<array<int,3>> allocation, maximum;
    array<int,3> detectionAvailable{};
    vector<array<int,3>> detectionAllocation, request;
};

static void require(bool ok, const string& msg) {
    if (!ok) throw runtime_error(msg);
}

InputData readInput(const string& path) {
    ifstream in(path);
    require(in.good(), "Cannot open input file: " + path);
    InputData d;
    string tag;
    int n;
    while (in >> tag) {
        if (!tag.empty() && tag[0] == '#') { string ignored; getline(in, ignored); continue; }
        if (tag == "JOBS") {
            in >> n;
            require(n > 0 && n <= 100, "JOBS count must be 1..100");
            for (int i=0;i<n;i++) {
                PCB p;
                in >> p.pid >> p.arrival >> p.burst >> p.priority >> p.memory >> p.track;
                require(in.good(), "Invalid job row in input file");
                require(!p.pid.empty() && p.arrival >= 0 && p.burst > 0 &&
                        p.priority >= 0 && p.memory > 0 && p.track >= 0 && p.track <= 199,
                        "Invalid values for job " + p.pid);
                p.remaining = p.burst;
                d.jobs.push_back(p);
            }
        } else if (tag == "HOLES") {
            in >> n;
            require(n > 0 && n <= 100, "HOLES count must be 1..100");
            d.holes.resize(n);
            for (int &x : d.holes) { in >> x; require(x > 0, "Hole sizes must be positive"); }
        } else if (tag == "BANKER") {
            for (int &x : d.bankerAvailable) in >> x;
            d.allocation.resize(5); d.maximum.resize(5);
            for (int i=0;i<5;i++) {
                for (int &x : d.allocation[i]) in >> x;
                for (int &x : d.maximum[i]) in >> x;
            }
        } else if (tag == "QUANTUM") {
            in >> d.quantum;
            require(d.quantum > 0, "Round Robin quantum must be positive");
        } else if (tag == "BANKER_REQUESTS") {
            in >> n;
            require(n > 0 && n <= 100, "BANKER_REQUESTS count must be 1..100");
            d.bankerRequests.resize(n);
            for (auto &r : d.bankerRequests) for (int &x : r) in >> x;
        } else if (tag == "DETECTION") {
            for (int &x : d.detectionAvailable) in >> x;
            d.detectionAllocation.resize(5); d.request.resize(5);
            for (int i=0;i<5;i++) {
                for (int &x : d.detectionAllocation[i]) in >> x;
                for (int &x : d.request[i]) in >> x;
            }
        } else {
            throw runtime_error("Unknown input section: " + tag);
        }
        require(in.good(), "Malformed input near section " + tag);
    }
    require(!d.jobs.empty() && !d.holes.empty() && d.allocation.size()==5 &&
            d.detectionAllocation.size()==5 && d.bankerRequests.size()==3,
            "Input file is missing one or more sections");
    return d;
}

void printLine(char c='-', int n=90) { cout << string(n,c) << '\n'; }

void processManagement(const vector<PCB>& jobs) {
    cout << "\n========== REAL PROCESS CREATION (fork / waitpid) ==========\n";
    struct Child { pid_t osPid; string jobPid; };
    vector<Child> children;
    auto start = chrono::steady_clock::now();
    for (const auto& p : jobs) {
        pid_t id = fork();
        if (id < 0) { cerr << "fork failed for " << p.pid << ": " << strerror(errno) << '\n'; continue; }
        if (id == 0) {
            int numericPid = 0;
            for (char c : p.pid) if (isdigit(static_cast<unsigned char>(c))) numericPid = numericPid*10 + (c-'0');
            _exit(numericPid % 256);
        }
        children.push_back({id,p.pid});
    }
    cout << left << setw(12) << "Job PID" << setw(16) << "Child OS PID"
         << setw(16) << "Exit status" << "Reap time (ms)\n";
    for (const auto& ch : children) {
        int status=0;
        pid_t r;
        do { r = waitpid(ch.osPid, &status, 0); } while (r < 0 && errno == EINTR);
        auto ms = chrono::duration_cast<chrono::milliseconds>(chrono::steady_clock::now()-start).count();
        if (r > 0 && WIFEXITED(status))
            cout << left << setw(12) << ch.jobPid << setw(16) << r
                 << setw(16) << WEXITSTATUS(status) << ms << '\n';
        else
            cout << left << setw(12) << ch.jobPid << setw(16) << ch.osPid << "wait error\n";
    }
    cout << "All successfully created children have been reaped; no child is intentionally left running.\n";
}

struct ScheduleResult {
    string name;
    vector<string> gantt;
    vector<int> ganttDuration;
    vector<int> ct,tat,wt;
    int switches{};
    double avgWT{}, avgTAT{};
};

ScheduleResult runScheduler(const vector<PCB>& jobs, const string& alg, int quantum) {
    int n=(int)jobs.size(), done=0, t=0, last=-1;
    vector<int> rem(n), ct(n,-1), tat(n), wt(n);
    vector<string> gantt;
    vector<int> ganttDuration;
    for(int i=0;i<n;i++) rem[i]=jobs[i].burst;
    int switches=0;
    auto better = [&](int a,int b) {
        if (b<0) return true;
        if (alg=="SJF") return tie(jobs[a].burst,jobs[a].arrival,jobs[a].pid) <
                                      tie(jobs[b].burst,jobs[b].arrival,jobs[b].pid);
        if (alg=="LJF") return tie(jobs[a].burst,jobs[a].arrival,jobs[a].pid) >
                                      tie(jobs[b].burst,jobs[b].arrival,jobs[b].pid);
        if (alg=="Priority") return tie(jobs[a].priority,jobs[a].arrival,jobs[a].pid) <
                                           tie(jobs[b].priority,jobs[b].arrival,jobs[b].pid);
        if (alg=="LRTF") {
            if (rem[a] != rem[b]) return rem[a] > rem[b];
            if (jobs[a].arrival != jobs[b].arrival) return jobs[a].arrival < jobs[b].arrival;
            return jobs[a].pid < jobs[b].pid;
        }
        return tie(jobs[a].arrival,jobs[a].pid) < tie(jobs[b].arrival,jobs[b].pid);
    };
    int rrIndex=0;
    while(done<n) {
        vector<int> ready;
        for(int i=0;i<n;i++) if(rem[i]>0 && jobs[i].arrival<=t) ready.push_back(i);
        if(ready.empty()) {
            if (!gantt.empty() && gantt.back()=="IDLE") ganttDuration.back()++;
            else { gantt.push_back("IDLE"); ganttDuration.push_back(1); }
            t++;
            last=-1;
            continue;
        }
        int chosen=-1;
        if(alg=="RR") {
            // Circular scan from the process after the last dispatched one.
            for(int k=0;k<n;k++) {
                int i=(rrIndex+k)%n;
                if(rem[i]>0 && jobs[i].arrival<=t) { chosen=i; rrIndex=(i+1)%n; break; }
            }
        } else {
            for(int i:ready) if(better(i,chosen)) chosen=i;
        }
        if(chosen<0) { t++; continue; }
        if(last!=-1 && last!=chosen) switches++;
        last=chosen;
        int runFor=1;
        if(alg=="FCFS" || alg=="SJF" || alg=="LJF") runFor=rem[chosen];
        else if(alg=="RR") runFor=min(quantum,rem[chosen]);
        // Preemptive Priority and LRTF reconsider the selected process every time unit.
        for(int k=0;k<runFor;k++) {
            if (gantt.empty() || gantt.back()!=jobs[chosen].pid) {
                gantt.push_back(jobs[chosen].pid);
                ganttDuration.push_back(1);
            } else ganttDuration.back()++;
            rem[chosen]--; t++;
            if(rem[chosen]==0) { ct[chosen]=t; done++; break; }
            if(alg=="Priority" || alg=="LRTF") break;
        }
    }
    double sw=0, st=0;
    for(int i=0;i<n;i++) {
        tat[i]=ct[i]-jobs[i].arrival;
        wt[i]=tat[i]-jobs[i].burst;
        sw+=wt[i]; st+=tat[i];
    }
    return {alg,gantt,ganttDuration,ct,tat,wt,switches,sw/n,st/n};
}

void scheduling(const vector<PCB>& jobs, int quantum) {
    cout << "\n========== PROCESS MANAGEMENT & CPU SCHEDULING ==========\n";
    processManagement(jobs);
    vector<ScheduleResult> results;
    for(string a: {"FCFS","SJF","Priority","RR","LJF","LRTF"})
        results.push_back(runScheduler(jobs,a,quantum));
    for(const auto& r:results) {
        printLine('=');
        cout << "\n" << r.name << " | Gantt chart (each label is one continuous CPU segment)\n";
        int clock=0;
        cout << clock;
        for (int i=0;i<(int)r.gantt.size();i++) {
            clock += r.ganttDuration[i];
            cout << " | " << r.gantt[i] << " | " << clock;
        }
        cout << "\n";
        cout << left << setw(10) << "PID" << setw(8) << "CT" << setw(8) << "TAT" << "WT\n";
        for(int i=0;i<(int)jobs.size();i++)
            cout << left << setw(10) << jobs[i].pid << setw(8) << r.ct[i]
                 << setw(8) << r.tat[i] << r.wt[i] << '\n';
        cout << fixed << setprecision(2) << "Average Waiting Time: " << r.avgWT
             << " | Average Turnaround Time: " << r.avgTAT
             << " | Context switches: " << r.switches << '\n';
    }
    auto best=min_element(results.begin(),results.end(),[](auto&a,auto&b){return a.avgWT<b.avgWT;});
    cout << "\nCPU comparison (lower average waiting time is better)\n";
    cout << left << setw(14) << "Algorithm" << setw(18) << "Avg WT" << setw(18) << "Avg TAT" << "Switches\n";
    for(auto&r:results) cout<<left<<setw(14)<<r.name<<setw(18)<<fixed<<setprecision(2)<<r.avgWT
                              <<setw(18)<<r.avgTAT<<r.switches<<'\n';
    cout << "Recommendation: " << best->name << " has the lowest average waiting time for this workload.\n";
    cout << "Starvation risk: preemptive Priority may starve low-priority jobs; SJF/LJF can delay long/short jobs respectively; LRTF can delay short jobs. FCFS and RR avoid indefinite priority-based starvation.\n";
}

struct BufferItem { int jobIndex; bool stop; };
void producerConsumer(const vector<PCB>& jobs) {
    cout << "\n========== PRODUCER-CONSUMER (3 submitters, 2 dispatchers, capacity 3) ==========\n";
    queue<BufferItem> buffer;
    sem_t emptySlots, fullSlots;
    sem_init(&emptySlots,0,3); sem_init(&fullSlots,0,0);
    mutex m, out;
    vector<int> consumed(jobs.size(),0);
    auto producer=[&](int id) {
        for(int i=id;i<(int)jobs.size();i+=3) {
            sem_wait(&emptySlots);
            { lock_guard<mutex> lock(m); buffer.push({i,false}); }
            sem_post(&fullSlots);
        }
    };
    auto consumer=[&]() {
        while(true) {
            sem_wait(&fullSlots);
            BufferItem item;
            { lock_guard<mutex> lock(m); item=buffer.front(); buffer.pop(); }
            sem_post(&emptySlots);
            if(item.stop) break;
            { lock_guard<mutex> lock(out); consumed[item.jobIndex]++; cout<<"Dispatcher handled "<<jobs[item.jobIndex].pid<<'\n'; }
        }
    };
    thread d1(consumer), d2(consumer);
    vector<thread> ps;
    for(int i=0;i<3;i++) ps.emplace_back(producer,i);
    for(auto &th:ps) th.join();
    // Two sentinels guarantee both dispatcher threads exit cleanly.
    for(int i=0;i<2;i++) {
        sem_wait(&emptySlots);
        { lock_guard<mutex> lock(m); buffer.push({-1,true}); }
        sem_post(&fullSlots);
    }
    d1.join(); d2.join();
    sem_destroy(&emptySlots); sem_destroy(&fullSlots);
    int ok=0; for(int x:consumed) if(x==1) ok++;
    cout<<"Verification: "<<ok<<"/"<<jobs.size()<<" jobs consumed exactly once.\n";
}

class WriterPreferredRW {
    mutex m; condition_variable cv;
    int readers=0, waitingWriters=0; bool writer=false;
public:
    void lockRead(){ unique_lock<mutex> l(m); cv.wait(l,[&]{return !writer && waitingWriters==0;}); ++readers; }
    void unlockRead(){ lock_guard<mutex> l(m); if(--readers==0) cv.notify_all(); }
    void lockWrite(){ unique_lock<mutex> l(m); ++waitingWriters; cv.wait(l,[&]{return !writer && readers==0;}); --waitingWriters; writer=true; }
    void unlockWrite(){ lock_guard<mutex> l(m); writer=false; cv.notify_all(); }
};

void readerWriter() {
    cout<<"\n========== READER-WRITER (writer-preference lock) ==========\n";
    WriterPreferredRW rw; vector<int> processTable{1,2,3,4,5,6}; mutex logMutex;
    auto stamp=[] { auto now=chrono::system_clock::now(); time_t tt=chrono::system_clock::to_time_t(now);
        tm tmv=*localtime(&tt); ostringstream os; os<<put_time(&tmv,"%H:%M:%S"); return os.str(); };
    vector<thread> ts;
    for(int r=1;r<=3;r++) ts.emplace_back([&,r]{
        for(int k=0;k<2;k++){ rw.lockRead(); int size=(int)processTable.size();
            {lock_guard<mutex> l(logMutex); cout<<"["<<stamp()<<"] Monitor "<<r<<" READ table size="<<size<<'\n';}
            this_thread::sleep_for(chrono::milliseconds(15)); rw.unlockRead(); }
    });
    ts.emplace_back([&]{
        for(int k=0;k<3;k++){ rw.lockWrite(); processTable.push_back(7+k);
            {lock_guard<mutex> l(logMutex); cout<<"["<<stamp()<<"] Kernel WRITE added process "<<7+k<<'\n';}
            this_thread::sleep_for(chrono::milliseconds(20)); rw.unlockWrite(); }
    });
    for(auto&t:ts)t.join();
    cout<<"Writer-preference policy blocks new readers while a writer is waiting, preventing writer starvation.\n";
}

void raceDemo() {
    cout<<"\n========== RACE CONDITION DEMONSTRATION ==========\n";
    constexpr int THREADS=4, LOOPS=100000;
    long long unsafeCounter=0;
    vector<thread> a;
    for(int i=0;i<THREADS;i++) a.emplace_back([&]{for(int j=0;j<LOOPS;j++) unsafeCounter++;});
    for(auto&t:a)t.join();
    long long safeCounter=0; mutex m; a.clear();
    for(int i=0;i<THREADS;i++) a.emplace_back([&]{for(int j=0;j<LOOPS;j++){lock_guard<mutex> l(m);safeCounter++;}});
    for(auto&t:a)t.join();
    cout<<"Expected value: "<<(long long)THREADS*LOOPS<<"\nWithout mutex (data race; result is undefined): "<<unsafeCounter
        <<"\nWith mutex: "<<safeCounter<<"\n";
    cout<<"The unprotected increments can overlap because read-modify-write is not atomic, so updates may be lost. "
        "A mutex allows only one thread at a time to update the counter, preserving all increments. "
        "The unprotected result is nondeterministic and, in C++, formally undefined behaviour.\n";
}

void multithreading(const vector<PCB>& jobs) {
    cout<<"\n========== MULTITHREADING & SYNCHRONIZATION ==========\n";
    producerConsumer(jobs); readerWriter(); raceDemo();
}

using Vec3=array<int,3>;
Vec3 add3(Vec3 a,Vec3 b){for(int i=0;i<3;i++)a[i]+=b[i];return a;}
bool le3(Vec3 a,Vec3 b){for(int i=0;i<3;i++)if(a[i]>b[i])return false;return true;}
int sum3(Vec3 a){return a[0]+a[1]+a[2];}
string pname(int i){return "P"+to_string(i);}

vector<int> bankerSafety(const vector<Vec3>& alloc,const vector<Vec3>& mx,Vec3 avail) {
    int n=(int)alloc.size(); vector<bool> finish(n,false); vector<int> seq;
    bool progress=true;
    while(progress){progress=false;
        for(int i=0;i<n;i++) if(!finish[i]){
            Vec3 need{}; for(int k=0;k<3;k++)need[k]=mx[i][k]-alloc[i][k];
            if(le3(need,avail)){avail=add3(avail,alloc[i]);finish[i]=true;seq.push_back(i);progress=true;}
        }
    }
    if((int)seq.size()!=n)return {};
    return seq;
}
vector<int> detectDeadlock(const vector<Vec3>& alloc,const vector<Vec3>& req,Vec3 avail) {
    int n=(int)alloc.size(); vector<bool> finish(n,false);
    for(int i=0;i<n;i++) if(sum3(alloc[i])==0)finish[i]=true;
    bool progress=true;
    while(progress){progress=false;for(int i=0;i<n;i++)if(!finish[i]&&le3(req[i],avail)){
        avail=add3(avail,alloc[i]);finish[i]=true;progress=true;}}
    vector<int> dead;for(int i=0;i<n;i++)if(!finish[i])dead.push_back(i);return dead;
}
void showVec(Vec3 v){cout<<"("<<v[0]<<","<<v[1]<<","<<v[2]<<")";}
void deadlockModule(const InputData& d) {
    cout<<"\n========== DEADLOCK AVOIDANCE, DETECTION & RECOVERY ==========\n";
    auto alloc=d.allocation,mx=d.maximum; Vec3 avail=d.bankerAvailable;
    cout<<"Banker's initial safety check: ";
    auto seq=bankerSafety(alloc,mx,avail);
    if(seq.empty())cout<<"UNSAFE\n";else{cout<<"SAFE sequence: ";for(int i:seq)cout<<pname(i)<<" ";cout<<'\n';}
    for (const auto& row : d.bankerRequests) {
        int process = row[0];
        Vec3 request{row[1],row[2],row[3]};
        struct RequestItem { int p; Vec3 v; };
        RequestItem rq{process,request};
        Vec3 need{};for(int k=0;k<3;k++)need[k]=mx[rq.p][k]-alloc[rq.p][k];
        cout<<"Request "<<pname(rq.p)<<" ";showVec(rq.v);cout<<": ";
        if(!le3(rq.v,need)){cout<<"DENIED (exceeds need)\n";continue;}
        if(!le3(rq.v,avail)){cout<<"DENIED (resources not available)\n";continue;}
        Vec3 oldAvail=avail;avail={avail[0]-rq.v[0],avail[1]-rq.v[1],avail[2]-rq.v[2]};
        alloc[rq.p]=add3(alloc[rq.p],rq.v);
        auto s=bankerSafety(alloc,mx,avail);
        if(s.empty()){alloc[rq.p]={alloc[rq.p][0]-rq.v[0],alloc[rq.p][1]-rq.v[1],alloc[rq.p][2]-rq.v[2]};avail=oldAvail;
            cout<<"DENIED (leaves system unsafe)\n";}
        else{cout<<"GRANTED; safe sequence: ";for(int i:s)cout<<pname(i)<<" ";cout<<'\n';}
    }
    auto da=d.detectionAllocation; auto rq=d.request; Vec3 dv=d.detectionAvailable;
    auto dead=detectDeadlock(da,rq,dv);
    cout<<"\nDetection: deadlocked processes = ";
    if(dead.empty())cout<<"none\n";else{for(int i:dead)cout<<pname(i)<<" ";cout<<'\n';}
    vector<int> victims, completion;
    while(!dead.empty()){
        int victim=*min_element(dead.begin(),dead.end(),[&](int a,int b){
            if (sum3(da[a]) != sum3(da[b])) return sum3(da[a]) < sum3(da[b]);
            return a < b;
        });
        victims.push_back(victim); dv=add3(dv,da[victim]); da[victim]={0,0,0}; rq[victim]={0,0,0};
        completion.push_back(victim);
        cout<<"Recovery: terminate "<<pname(victim)<<", release resources; Available=";
        showVec(dv);cout<<"\nAllocation state:\n";
        for(int i=0;i<5;i++){cout<<pname(i)<<" ";showVec(da[i]);cout<<'\n';}
        dead=detectDeadlock(da,rq,dv);
    }
    cout<<"Victim order: ";if(victims.empty())cout<<"none";else for(int i:victims)cout<<pname(i)<<" ";cout<<"\n";
    cout<<"Final completion sequence: ";for(int i:completion)cout<<pname(i)<<" ";cout<<"(remaining processes can complete)\n";
}

void printMemory(const vector<int>& holes, const vector<vector<pair<string,int>>>& allocated) {
    cout << "Memory map: ";
    for (int i=0;i<(int)holes.size();i++) {
        cout << "{";
        for (const auto& block : allocated[i]) cout << block.first << ":" << block.second << "KB ";
        if (holes[i] > 0) cout << "Hole:" << holes[i] << "KB";
        cout << "} ";
    }
    cout << "\nHole list: ";
    for (int x : holes) if (x > 0) cout << x << "KB ";
    cout << "\n";
}
void memoryStrategy(const vector<PCB>& jobs,const vector<int>& initial,const string& mode) {
    cout << "\n--- " << mode << " ---\n";
    vector<int> holes=initial;
    vector<vector<pair<string,int>>> allocated(holes.size());
    int cursor=0;
    vector<string> failed;
    for (int p=0;p<(int)jobs.size();p++) {
        int chosen=-1;
        if (mode=="Best Fit") {
            for (int i=0;i<(int)holes.size();i++) if (holes[i]>=jobs[p].memory &&
                (chosen<0 || holes[i]<holes[chosen])) chosen=i;
        } else if (mode=="Worst Fit") {
            for (int i=0;i<(int)holes.size();i++) if (holes[i]>=jobs[p].memory &&
                (chosen<0 || holes[i]>holes[chosen])) chosen=i;
        } else {
            for (int k=0;k<(int)holes.size();k++) {
                int i=(cursor+k)%holes.size();
                if (holes[i]>=jobs[p].memory) { chosen=i; break; }
            }
        }
        if (chosen<0) {
            failed.push_back(jobs[p].pid);
            cout << jobs[p].pid << " (" << jobs[p].memory << " KB): NOT ALLOCATED\n";
        } else {
            cout << jobs[p].pid << " (" << jobs[p].memory << " KB) allocated in partition " << chosen+1 << '\n';
            allocated[chosen].push_back({jobs[p].pid,jobs[p].memory});
            holes[chosen]-=jobs[p].memory;
            if (mode=="Next Fit") cursor=(chosen+1)%holes.size();
        }
        printMemory(holes,allocated);
    }
    int total=accumulate(holes.begin(),holes.end(),0);
    int largest=holes.empty()?0:*max_element(holes.begin(),holes.end());
    cout << "Unallocated: ";
    if (failed.empty()) cout << "none"; else for (const auto& x:failed) cout << x << " ";
    cout << "\nTotal free=" << total << " KB, largest hole=" << largest << " KB\n";
    for (const auto& name:failed) {
        auto it=find_if(jobs.begin(),jobs.end(),[&](const PCB& p){return p.pid==name;});
        cout << name << ": " << (total>=it->memory ? "external fragmentation" : "insufficient total free memory") << '\n';
    }
}
void memoryManagement(const vector<PCB>& jobs,const vector<int>& holes) {
    cout<<"\n========== DYNAMIC MEMORY ALLOCATION ==========\n";
    memoryStrategy(jobs,holes,"Best Fit");memoryStrategy(jobs,holes,"Worst Fit");memoryStrategy(jobs,holes,"Next Fit");
}

struct DiskResult{string name;vector<int> order;int movement{};};
DiskResult diskRun(const vector<int>& req,int head,const string& alg) {
    vector<int> sorted=req;sort(sorted.begin(),sorted.end());
    vector<int> order;int movement=0,pos=head;
    auto service=[&](int x){movement+=abs(x-pos);pos=x;order.push_back(x);};
    if(alg=="FCFS"){for(int x:req)service(x);}
    else if(alg=="SCAN"||alg=="C-SCAN"){
        vector<int> up,down;for(int x:sorted)(x>=head?up:down).push_back(x);
        for(int x:up)service(x);
        if(alg=="SCAN"){if(pos!=199){movement+=199-pos;pos=199;}for(auto it=down.rbegin();it!=down.rend();++it)service(*it);}
        else{movement+=199-pos;pos=199;movement+=199;pos=0;for(int x:down)service(x);}
    } else { // LOOK
        vector<int> up,down;for(int x:sorted)(x>=head?up:down).push_back(x);
        for (int x : up) service(x);
        for (auto it=down.rbegin(); it!=down.rend(); ++it) service(*it);
    }
    return {alg,order,movement};
}
void diskScheduling(const vector<PCB>& jobs) {
    cout<<"\n========== DISK SCHEDULING (initial head 53, upward) ==========\n";
    vector<int> q;for(auto&p:jobs)q.push_back(p.track);
    vector<DiskResult> rs;for(string a:{"FCFS","SCAN","C-SCAN","LOOK"})rs.push_back(diskRun(q,53,a));
    for(auto&r:rs){cout<<r.name<<" service order: ";for(int x:r.order)cout<<x<<" ";cout<<"\n";
        cout<<"Seek distance per request (in service order): ";int prev=53;for(int x:r.order){cout<<abs(x-prev)<<" ";prev=x;}cout<<"\nTotal head movement: "<<r.movement<<" tracks\n\n";}
    auto best=min_element(rs.begin(),rs.end(),[](auto&a,auto&b){return a.movement<b.movement;});
    cout<<"Recommendation: "<<best->name<<" has the least total head movement for this request queue.\n";
}

void runAll(const InputData& d) {
    scheduling(d.jobs,d.quantum);
    multithreading(d.jobs);
    deadlockModule(d);
    memoryManagement(d.jobs,d.holes);
    diskScheduling(d.jobs);
}

int main(int argc,char*argv[]) {
    try {
        string input=(argc>1?argv[1]:"input.txt");
        InputData data=readInput(input);
        cout<<"============================================================\n"
            <<"                 NIIT-OS SIMULATOR\n"
            <<"       Integrated Operating Systems Lab (C++17)\n"
            <<"============================================================\n";
        while(true){
            cout<<"\nMENU\n1. Process management and CPU scheduling\n2. Multithreading and synchronization\n"
                <<"3. Deadlock management\n4. Memory management\n5. Disk scheduling\n6. Run all modules\n0. Exit\nChoice: ";
            int c;if(!(cin>>c)){cin.clear();cin.ignore(INT_MAX,'\n');cout<<"Invalid input.\n";continue;}
            if(c==0)break;
            switch(c){
                case 1:scheduling(data.jobs,data.quantum);break;
                case 2:multithreading(data.jobs);break;
                case 3:deadlockModule(data);break;
                case 4:memoryManagement(data.jobs,data.holes);break;
                case 5:diskScheduling(data.jobs);break;
                case 6:runAll(data);break;
                default:cout<<"Choose a valid menu option.\n";
            }
        }
        cout<<"NIIT-OS Simulator closed successfully.\n";
    } catch(const exception&e) {
        cerr<<"ERROR: "<<e.what()<<'\n';
        return 1;
    }
    return 0;
}
