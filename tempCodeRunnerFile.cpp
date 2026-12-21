
#include <iostream>
#include <fstream>
#include <string>
using namespace std;

const int MAX = 100;

enum Type
{
    GENERAL,
    CARDIAC,
    TRAUMA
};

enum Status
{
    WAITING,
    IN_TREATMENT,
    DONE
};

enum State
{
    FREE,
    BUSY,
    OFF
};

struct Patient
{
    int id;
    int severity;
    int arrival;
    int due;
    int duration;
    int start;
    int finish;
    int wait;
    int doctorID;
    int roomID;
    Type type;
    Status status;
};

struct Event
{
    int time;
    string kind;
    int id;
    int severity;
    Type type;
    int duration;
};

struct Resource
{
    int id;
    int capability;
    State state;
    bool offPending;
    int busyMinutes;
};

struct EventNode
{
    Event data;
    EventNode* next;
};

struct AVLNode
{
    Patient data;
    AVLNode* left;
    AVLNode* right;
    int height;
};

class EventQueue
{
private:
    EventNode* front;
    EventNode* rear;

public:
    EventQueue()
    {
        front = NULL;
        rear = NULL;
    }

    void enqueue(Event e)
    {
        EventNode* node = new EventNode;

        node->data = e;
        node->next = NULL;

        if (front == NULL)
        {
            front = node;
            rear = node;
        }
        else
        {
            rear->next = node;
            rear = node;
        }
    }

    bool empty()
    {
        return front == NULL;
    }

    Event getFront()
    {
        return front->data;
    }

    void dequeue()
    {
        if (front == NULL)
            return;

        EventNode* temp = front;

        front = front->next;

        if (front == NULL)
            rear = NULL;

        delete temp;
    }

    ~EventQueue()
    {
        while (!empty())
            dequeue();
    }
};

class AVLTree
{
private:
    AVLNode* root;

    int height(AVLNode* node)
    {
        if (node == NULL)
            return 0;

        return node->height;
    }

    int maxValue(int a, int b)
    {
        if (a > b)
            return a;

        return b;
    }

    int balance(AVLNode* node)
    {
        if (node == NULL)
            return 0;

        return height(node->left) - height(node->right);
    }

    AVLNode* rotateRight(AVLNode* y)
    {
        AVLNode* x = y->left;
        AVLNode* temp = x->right;

        x->right = y;
        y->left = temp;

        y->height = 1 + maxValue(
            height(y->left),
            height(y->right)
        );

        x->height = 1 + maxValue(
            height(x->left),
            height(x->right)
        );

        return x;
    }

    AVLNode* rotateLeft(AVLNode* x)
    {
        AVLNode* y = x->right;
        AVLNode* temp = y->left;

        y->left = x;
        x->right = temp;

        x->height = 1 + maxValue(
            height(x->left),
            height(x->right)
        );

        y->height = 1 + maxValue(
            height(y->left),
            height(y->right)
        );

        return y;
    }

    AVLNode* insertNode(AVLNode* node, Patient p)
    {
        if (node == NULL)
        {
            AVLNode* newNode = new AVLNode;

            newNode->data = p;
            newNode->left = NULL;
            newNode->right = NULL;
            newNode->height = 1;

            return newNode;
        }

        if (p.id < node->data.id)
        {
            node->left = insertNode(node->left, p);
        }
        else if (p.id > node->data.id)
        {
            node->right = insertNode(node->right, p);
        }
        else
        {
            return node;
        }

        node->height = 1 + maxValue(
            height(node->left),
            height(node->right)
        );

        int b = balance(node);

        if (b > 1 && p.id < node->left->data.id)
            return rotateRight(node);

        if (b < -1 && p.id > node->right->data.id)
            return rotateLeft(node);

        if (b > 1 && p.id > node->left->data.id)
        {
            node->left = rotateLeft(node->left);
            return rotateRight(node);
        }

        if (b < -1 && p.id < node->right->data.id)
        {
            node->right = rotateRight(node->right);
            return rotateLeft(node);
        }

        return node;
    }

    Patient* searchNode(AVLNode* node, int id)
    {
        if (node == NULL)
            return NULL;

        if (node->data.id == id)
            return &node->data;

        if (id < node->data.id)
            return searchNode(node->left, id);

        return searchNode(node->right, id);
    }

    void destroy(AVLNode* node)
    {
        if (node == NULL)
            return;

        destroy(node->left);
        destroy(node->right);

        delete node;
    }

public:
    AVLTree()
    {
        root = NULL;
    }

    Patient* insert(Patient p)
    {
        if (search(p.id) != NULL)
            return NULL;

        root = insertNode(root, p);

        return search(p.id);
    }

    Patient* search(int id)
    {
        return searchNode(root, id);
    }

    AVLNode* getRoot()
    {
        return root;
    }

    ~AVLTree()
    {
        destroy(root);
    }
};

int getType(string name)
{
    if (name == "GENERAL")
        return GENERAL;

    if (name == "CARDIAC")
        return CARDIAC;

    if (name == "TRAUMA")
        return TRAUMA;

    return -1;
}

int allowedWait(int severity)
{
    if (severity == 1)
        return 5;

    if (severity == 2)
        return 15;

    if (severity == 3)
        return 30;

    if (severity == 4)
        return 60;

    return 120;
}

bool canTreat(int capability, Type type)
{
    if ((capability & (1 << type)) != 0)
        return true;

    return false;
}

int findResource(Resource resources[], int count, int id)
{
    for (int i = 0; i < count; i++)
    {
        if (resources[i].id == id)
            return i;
    }

    return -1;
}

int findFree(Resource resources[], int count, Type type)
{
    for (int i = 0; i < count; i++)
    {
        if (resources[i].state == FREE)
        {
            if (canTreat(resources[i].capability, type))
                return i;
        }
    }

    return -1;
}

bool higherPriority(Patient a, Patient b, int strategy, int time)
{
    if (strategy == 1)
    {
        if (a.arrival != b.arrival)
            return a.arrival < b.arrival;

        return a.id < b.id;
    }

    if (strategy == 2)
    {
        if (a.severity != b.severity)
            return a.severity < b.severity;

        if (a.arrival != b.arrival)
            return a.arrival < b.arrival;

        return a.id < b.id;
    }

    int priorityA =
        (6 - a.severity) * 100 +
        (time - a.arrival) * 2;

    int priorityB =
        (6 - b.severity) * 100 +
        (time - b.arrival) * 2;

    if (priorityA != priorityB)
        return priorityA > priorityB;

    if (a.arrival != b.arrival)
        return a.arrival < b.arrival;

    return a.id < b.id;
}

struct Selection
{
    Patient* patient;
    int doctor;
    int room;
};

void findBest(
    AVLNode* node,
    Resource doctors[],
    int doctorCount,
    Resource rooms[],
    int roomCount,
    int strategy,
    int time,
    Selection& best)
{
    if (node == NULL)
        return;

    findBest(
        node->left,
        doctors,
        doctorCount,
        rooms,
        roomCount,
        strategy,
        time,
        best
    );

    Patient* p = &node->data;

    if (p->status == WAITING)
    {
        int d = findFree(doctors, doctorCount, p->type);
        int r = findFree(rooms, roomCount, p->type);

        if (d != -1 && r != -1)
        {
            if (best.patient == NULL)
            {
                best.patient = p;
                best.doctor = d;
                best.room = r;
            }
            else
            {
                if (higherPriority(*p, *best.patient, strategy, time))
                {
                    best.patient = p;
                    best.doctor = d;
                    best.room = r;
                }
            }
        }
    }

    findBest(
        node->right,
        doctors,
        doctorCount,
        rooms,
        roomCount,
        strategy,
        time,
        best
    );
}

void completePatients(
    AVLNode* node,
    Resource doctors[],
    int doctorCount,
    Resource rooms[],
    int roomCount,
    int time)
{
    if (node == NULL)
        return;

    completePatients(
        node->left,
        doctors,
        doctorCount,
        rooms,
        roomCount,
        time
    );

    Patient* p = &node->data;

    if (p->status == IN_TREATMENT && p->finish <= time)
    {
        p->status = DONE;

        int d = findResource(doctors, doctorCount, p->doctorID);
        int r = findResource(rooms, roomCount, p->roomID);

        if (d != -1)
        {
            doctors[d].busyMinutes += p->duration;

            if (doctors[d].offPending)
                doctors[d].state = OFF;
            else
                doctors[d].state = FREE;

            doctors[d].offPending = false;
        }

        if (r != -1)
        {
            rooms[r].busyMinutes += p->duration;

            if (rooms[r].offPending)
                rooms[r].state = OFF;
            else
                rooms[r].state = FREE;

            rooms[r].offPending = false;
        }

        cout << "Patient " << p->id
             << " treatment completed." << endl;
    }

    completePatients(
        node->right,
        doctors,
        doctorCount,
        rooms,
        roomCount,
        time
    );
}

void doctorOn(Resource doctors[], int count, int id)
{
    int pos = findResource(doctors, count, id);

    if (pos == -1)
        return;

    doctors[pos].offPending = false;

    if (doctors[pos].state == OFF)
        doctors[pos].state = FREE;
}

void doctorOff(Resource doctors[], int count, int id)
{
    int pos = findResource(doctors, count, id);

    if (pos == -1)
        return;

    if (doctors[pos].state == BUSY)
        doctors[pos].offPending = true;
    else
        doctors[pos].state = OFF;
}

void roomOn(Resource rooms[], int count, int id)
{
    int pos = findResource(rooms, count, id);

    if (pos == -1)
        return;

    rooms[pos].offPending = false;

    if (rooms[pos].state == OFF)
        rooms[pos].state = FREE;
}

void roomOff(Resource rooms[], int count, int id)
{
    int pos = findResource(rooms, count, id);

    if (pos == -1)
        return;

    if (rooms[pos].state == BUSY)
        rooms[pos].offPending = true;
    else
        rooms[pos].state = OFF;
}

bool readEvents(EventQueue& events)
{
    ifstream file("events.txt");

    if (!file.is_open())
    {
        cout << "Cannot open events.txt" << endl;
        return false;
    }

    Event e;
    string kind;
    string typeName;
    int lastTime = -1;

    while (file >> e.time >> kind >> e.id)
    {
        e.kind = kind;
        e.severity = 0;
        e.duration = 0;
        e.type = GENERAL;

        if (e.time < 0 || e.time < lastTime || e.id <= 0)
        {
            cout << "Invalid event skipped." << endl;
            continue;
        }

        if (kind == "ARRIVE")
        {
            if (!(file >> e.severity >> typeName >> e.duration))
            {
                cout << "Invalid arrival event." << endl;
                file.close();
                return false;
            }

            int type = getType(typeName);

            if (e.severity < 1 || e.severity > 5 ||
                type == -1 || e.duration <= 0)
            {
                cout << "Invalid arrival event skipped." << endl;
                continue;
            }

            e.type = (Type)type;
        }
        else if (kind == "DETERIORATE")
        {
            if (!(file >> e.severity))
            {
                cout << "Invalid deterioration event." << endl;
                file.close();
                return false;
            }

            if (e.severity < 1 || e.severity > 5)
            {
                cout << "Invalid severity skipped." << endl;
                continue;
            }
        }
        else if (kind != "DOCTOR_ON" &&
                 kind != "DOCTOR_OFF" &&
                 kind != "ROOM_ON" &&
                 kind != "ROOM_OFF")
        {
            cout << "Unknown event skipped." << endl;
            continue;
        }

        events.enqueue(e);
        lastTime = e.time;
    }

    file.close();

    return true;
}

int readResources(
    string filename,
    Resource resources[],
    int maxCount)
{
    ifstream file(filename.c_str());

    if (!file.is_open())
    {
        cout << "Cannot open " << filename << endl;
        return 0;
    }

    int count = 0;
    int id;
    int capability;

    while (count < maxCount && file >> id >> capability)
    {
        if (id <= 0 || capability < 1 || capability > 7)
            continue;

        bool duplicate = false;

        for (int i = 0; i < count; i++)
        {
            if (resources[i].id == id)
                duplicate = true;
        }

        if (duplicate)
            continue;

        resources[count].id = id;
        resources[count].capability = capability;
        resources[count].state = FREE;
        resources[count].offPending = false;
        resources[count].busyMinutes = 0;

        count++;
    }

    file.close();

    return count;
}

void handleEvent(Event e, AVLTree& tree,
                 Resource doctors[], int doctorCount,
                 Resource rooms[], int roomCount)
{
    if (e.kind == "ARRIVE")
    {
        Patient p;

        p.id = e.id;
        p.severity = e.severity;
        p.arrival = e.time;
        p.due = e.time + allowedWait(e.severity);
        p.duration = e.duration;
        p.start = -1;
        p.finish = -1;
        p.wait = 0;
        p.doctorID = -1;
        p.roomID = -1;
        p.type = e.type;
        p.status = WAITING;

        Patient* saved = tree.insert(p);

        if (saved != NULL)
            cout << "Patient " << p.id << " arrived." << endl;
        else
            cout << "Duplicate patient ID skipped." << endl;
    }

    else if (e.kind == "DETERIORATE")
    {
        Patient* p = tree.search(e.id);

        if (p != NULL && p->status == WAITING)
        {
            if (e.severity < p->severity)
            {
                p->severity = e.severity;
                p->due = p->arrival + allowedWait(e.severity);

                cout << "Patient " << p->id
                     << " condition deteriorated." << endl;
            }
        }
    }

    else if (e.kind == "DOCTOR_ON")
    {
        doctorOn(doctors, doctorCount, e.id);
    }

    else if (e.kind == "DOCTOR_OFF")
    {
        doctorOff(doctors, doctorCount, e.id);
    }

    else if (e.kind == "ROOM_ON")
    {
        roomOn(rooms, roomCount, e.id);
    }

    else if (e.kind == "ROOM_OFF")
    {
        roomOff(rooms, roomCount, e.id);
    }
}

int getNextCompletion(AVLNode* node, int time)
{
    if (node == NULL)
        return 999999;

    int leftTime = getNextCompletion(node->left, time);
    int rightTime = getNextCompletion(node->right, time);

    int result = 999999;

    if (node->data.status == IN_TREATMENT)
    {
        if (node->data.finish > time)
            result = node->data.finish;
    }

    if (leftTime < result)
        result = leftTime;

    if (rightTime < result)
        result = rightTime;

    return result;
}

void printWaiting(AVLNode* node, int time,
                  Resource doctors[], int doctorCount,
                  Resource rooms[], int roomCount)
{
    if (node == NULL)
        return;

    printWaiting(node->left, time, doctors, doctorCount, rooms, roomCount);

    Patient p = node->data;

    if (p.status == WAITING)
    {
        int d = findFree(doctors, doctorCount, p.type);
        int r = findFree(rooms, roomCount, p.type);

        cout << "Patient " << p.id;

        if (d == -1 || r == -1)
            cout << " cannot be treated: compatible resource unavailable.";

        else
            cout << " is waiting for dispatch.";

        cout << " Waiting time: " << time - p.arrival << endl;
    }

    printWaiting(node->right, time, doctors, doctorCount, rooms, roomCount);
}

struct Results
{
    int total;
    int completed;
    int waiting;
    int totalWait;
    int maxWait;
    int criticalTotal;
    int criticalWait;
    int excessive;
    int endTime;
};

void calculateResults(AVLNode* node, Results& result, int time)
{
    if (node == NULL)
        return;

    calculateResults(node->left, result, time);

    Patient p = node->data;

    result.total++;

    int wait = 0;

    if (p.status == DONE || p.status == IN_TREATMENT)
        wait = p.start - p.arrival;
    else
        wait = time - p.arrival;

    if (p.status == DONE)
    {
        result.completed++;
        result.totalWait += wait;

        if (wait > result.maxWait)
            result.maxWait = wait;
    }

    if (p.status == WAITING)
        result.waiting++;

    if (p.severity == 1)
    {
        if (p.status == DONE || p.status == IN_TREATMENT)
        {
            result.criticalTotal++;
            result.criticalWait += wait;
        }
    }

    if (wait > allowedWait(p.severity))
        result.excessive++;

    calculateResults(node->right, result, time);
}

void runSimulation(int strategy)
{
    EventQueue events;

    if (!readEvents(events))
        return;

    Resource doctors[MAX];
    Resource rooms[MAX];

    int doctorCount = readResources("doctors.txt", doctors, MAX);
    int roomCount = readResources("rooms.txt", rooms, MAX);

    if (doctorCount == 0 || roomCount == 0)
    {
        cout << "Doctors or rooms are missing." << endl;
        return;
    }

    AVLTree tree;

    int time = 0;

    cout << "\n====================================\n";

    if (strategy == 0)
        cout << "PROPOSED PRIORITY STRATEGY\n";

    else if (strategy == 1)
        cout << "FIFO STRATEGY\n";

    else
        cout << "SEVERITY ONLY STRATEGY\n";

    cout << "====================================\n";

    while (!events.empty() || getNextCompletion(tree.getRoot(), time) != 999999)
    {
        int eventTime = 999999;
        int completionTime = getNextCompletion(tree.getRoot(), time);

        if (!events.empty())
            eventTime = events.getFront().time;

        if (eventTime < completionTime)
            time = eventTime;
        else
            time = completionTime;

        completePatients(
            tree.getRoot(),
            doctors,
            doctorCount,
            rooms,
            roomCount,
            time
        );

        while (!events.empty())
        {
            Event e = events.getFront();

            if (e.time != time)
                break;

            events.dequeue();

            handleEvent(
                e,
                tree,
                doctors,
                doctorCount,
                rooms,
                roomCount
            );
        }

        while (true)
        {
            Selection best;

            best.patient = NULL;
            best.doctor = -1;
            best.room = -1;

            findBest(
                tree.getRoot(),
                doctors,
                doctorCount,
                rooms,
                roomCount,
                strategy,
                time,
                best
            );

            if (best.patient == NULL)
                break;

            Patient* p = best.patient;

            p->status = IN_TREATMENT;
            p->start = time;
            p->finish = time + p->duration;
            p->wait = time - p->arrival;

            p->doctorID = doctors[best.doctor].id;
            p->roomID = rooms[best.room].id;

            doctors[best.doctor].state = BUSY;
            rooms[best.room].state = BUSY;

            cout << "Patient " << p->id
                 << " assigned to Doctor " << p->doctorID
                 << " and Room " << p->roomID << endl;
        }

        if (events.empty() &&
            getNextCompletion(tree.getRoot(), time) == 999999)
            break;
    }

    Results result;

    result.total = 0;
    result.completed = 0;
    result.waiting = 0;
    result.totalWait = 0;
    result.maxWait = 0;
    result.criticalTotal = 0;
    result.criticalWait = 0;
    result.excessive = 0;
    result.endTime = time;

    calculateResults(tree.getRoot(), result, time);

    cout << "\n========== FINAL RESULTS ==========\n";

    cout << "Total patients: " << result.total << endl;
    cout << "Completed patients: " << result.completed << endl;
    cout << "Waiting patients: " << result.waiting << endl;

    if (result.completed > 0)
    {
        cout << "Average waiting time: "
             << (double)result.totalWait / result.completed
             << endl;
    }
    else
    {
        cout << "Average waiting time: 0\n";
    }

    cout << "Maximum waiting time: " << result.maxWait << endl;

    if (result.criticalTotal > 0)
    {
        cout << "Average critical response time: "
             << (double)result.criticalWait / result.criticalTotal
             << endl;
    }
    else
    {
        cout << "Average critical response time: 0\n";
    }

    cout << "Patients exceeding waiting threshold: "
         << result.excessive << endl;

    cout << "\nDoctor utilization:\n";

    for (int i = 0; i < doctorCount; i++)
    {
        double utilization = 0;

        if (time > 0)
            utilization = (double)doctors[i].busyMinutes * 100 / time;

        cout << "Doctor " << doctors[i].id
             << ": " << utilization << "%\n";
    }

    cout << "\nRoom utilization:\n";

    for (int i = 0; i < roomCount; i++)
    {
        double utilization = 0;

        if (time > 0)
            utilization = (double)rooms[i].busyMinutes * 100 / time;

        cout << "Room " << rooms[i].id
             << ": " << utilization << "%\n";
    }

    cout << "\nPatients still waiting:\n";

    printWaiting(
        tree.getRoot(),
        time,
        doctors,
        doctorCount,
        rooms,
        roomCount
    );
}

int main()
{
    runSimulation(0);
    runSimulation(1);
    runSimulation(2);

    return 0;
}
