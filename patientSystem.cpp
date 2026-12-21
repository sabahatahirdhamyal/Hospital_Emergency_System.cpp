#include <iostream>
#include <fstream>
#include <string>
#include <vector>
enum Type { GENERAL, CARDIAC, TRAUMA };
enum Status { WAITING, IN_TREATMENT, DONE };
enum Strategy { PROPOSED, FIFO, SEVERITY_ONLY };
enum State { FREE, BUSY, OFF };
enum EventKind { ARRIVE, DETERIORATE, DOCTOR_ON, DOCTOR_OFF, ROOM_ON, ROOM_OFF };

struct Patient {
    int id, severity, arrival, due, duration;
    Type type;
    Status status;
    int heapPos;
};

struct Resource {
    int id;
    int capabilities;
    State state;
    bool offPending;
    int busyMinutes;
};

struct Event {
    int time;
    EventKind kind;
    int id;
    int severity;
    Type type;
    int duration;
};

struct Assignment { Patient* patient; int doctorId, roomId; };
struct Completion { int time, doctorId, roomId; Patient* patient; };

bool canTreat(int capabilities, Type t) {
    return (capabilities & (1 << t)) != 0;
}

int allowedWait(int severity) {
    const int limit[] = {0, 5, 15, 30, 60, 120};
    if (severity < 1 || severity > 5) return 120;
    return limit[severity];
}

int tier(int severity) {
    return severity == 1 ? 0 : severity == 2 ? 1 : 2;
}


using namespace std;

class AVLTree
{
private:
    struct Node
    {
        Patient data;
        Node *left;
        Node *right;
        int height;
    };

    Node *root;

    int height(Node *node) const
    {
        if (node == NULL)
            return 0;
        return node->height;
    }

int maxVal(int a, int b) const
{
    if (a > b)
        return a;
    else
        return b;
}

    int balance(Node *node) const
    {
        if (node == NULL)
            return 0;
        return height(node->left) - height(node->right);
    }

    Node *rotateRight(Node *y)
    {
        Node *x = y->left;
        Node *temp = x->right;

        x->right = y;
        y->left = temp;

        y->height = 1 + maxVal(height(y->left), height(y->right));
        x->height = 1 + maxVal(height(x->left), height(x->right));
        return x;
    }

    Node *rotateLeft(Node *x)
    {
        Node *y = x->right;
        Node *temp = y->left;

        y->left = x;
        x->right = temp;

        x->height = 1 + maxVal(height(x->left), height(x->right));
        y->height = 1 + maxVal(height(y->left), height(y->right));
        return y;
    }

    Node *insertNode(Node *node, const Patient &p)
    {
        if (node == NULL)
        {
            Node *newNode = new Node;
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

        node->height = 1 + maxVal(height(node->left), height(node->right));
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

    Patient *findNode(Node *node, int id)
    {
        if (node == NULL)
            return NULL;
        if (id == node->data.id)
            return &node->data;
        if (id < node->data.id)
            return findNode(node->left, id);
        return findNode(node->right, id);
    }

    void destroy(Node *node)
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

    Patient *insert(const Patient &p)
    {
        if (find(p.id) != NULL)
            return NULL;
        root = insertNode(root, p);
        return find(p.id);
    }

    Patient *find(int id)
    {
        return findNode(root, id);
    }

    int getHeight() const
    {
        return height(root);
    }

    ~AVLTree()
    {
        destroy(root);
    }
};


class EventQueue
{
private:
    struct Node
    {
        Event data;
        Node *next;
    };

    Node *frontNode;
    Node *rearNode;

public:
    EventQueue()
{
    frontNode = NULL;
    rearNode = NULL;
}

    void enqueue(const Event &ev)
    {
        Node *newNode = new Node;
        newNode->data = ev;
        newNode->next = NULL;

        if (rearNode == NULL)
        {
            frontNode = newNode;
            rearNode = newNode;
        }
        else
        {
            rearNode->next = newNode;
            rearNode = newNode;
        }
    }

    Event front()
    {

        return frontNode->data;
    }

    void dequeue()
    {
        if (frontNode == NULL)
            return;
        Node *temp = frontNode;
        frontNode = frontNode->next;
        if (frontNode == NULL)
            rearNode = NULL;
        delete temp;
    }

    bool empty()
    {
        return frontNode == NULL;
    }

    ~EventQueue()
    {
        while (!empty())
            dequeue();
    }
};


int kindFromText(const string &text)
{
    if (text == "ARRIVE")
        return ARRIVE;
    if (text == "DETERIORATE")
        return DETERIORATE;
    if (text == "DOCTOR_ON")
        return DOCTOR_ON;
    if (text == "DOCTOR_OFF")
        return DOCTOR_OFF;
    if (text == "ROOM_ON")
        return ROOM_ON;
    if (text == "ROOM_OFF")
        return ROOM_OFF;
    return -1;
}

int typeFromText(const string &text)
{
    if (text == "GENERAL")
        return GENERAL;
    if (text == "CARDIAC")
        return CARDIAC;
    if (text == "TRAUMA")
        return TRAUMA;
    return -1;
}

bool idExists(const int ids[], int count, int id)
{
    for (int i = 0; i < count; i++)
    {
        if (ids[i] == id)
            return true;
    }
    return false;
}

class FileReader
{
public:
    int readEvents(const string &filename, EventQueue &q)
    {
        ifstream file(filename.c_str());
        if (!file.is_open())
        {
            cout << "Could not open " << filename << endl;
            return 0;
        }

        const int MAX_IDS = 5000;
        int usedIds[MAX_IDS];
        int usedCount = 0;
        int count = 0;
        int lastTime = -1;
        int lineNo = 0;

        Event ev;
        string kindText, typeText, extra;

        while (file >> ev.time >> kindText >> ev.id)
        {
            lineNo++;
            string error = "";
            ev.severity = 0;
            ev.type = GENERAL;
            ev.duration = 0;

            int kind = kindFromText(kindText);
            if (kind == -1)
            {
                error = "unknown event kind";
            }
            else if (ev.time < 0 || ev.id <= 0)
            {
                error = "time must be non-negative and ID must be positive";
            }
            else if (ev.time < lastTime)
            {
                error = "events must be in time order";
            }
            else
            {
                ev.kind = (EventKind)kind;

                if (ev.kind == ARRIVE)
                {
                    if (idExists(usedIds, usedCount, ev.id))
                    {
                        error = "duplicate patient ID";
                    }
                    else if (!(file >> ev.severity >> typeText >> ev.duration))
                    {
                        error = "incomplete ARRIVE event";
                    }
                    else
                    {
                        int type = typeFromText(typeText);
                        if (ev.severity < 1 || ev.severity > 5)
                            error = "severity must be from 1 to 5";
                        else if (type == -1)
                            error = "unknown treatment type";
                        else if (ev.duration <= 0)
                            error = "duration must be positive";
                        else
                            ev.type = (Type)type;
                    }
                }
                else if (ev.kind == DETERIORATE)
                {
                    if (!(file >> ev.severity))
                        error = "incomplete DETERIORATE event";
                    else if (ev.severity < 1 || ev.severity > 5)
                        error = "severity must be from 1 to 5";
                }
            }

            getline(file, extra); 

            if (error.empty())
            {
                q.enqueue(ev);
                lastTime = ev.time;
                count++;
                if (ev.kind == ARRIVE && usedCount < MAX_IDS)
                {
                    usedIds[usedCount] = ev.id;
                    usedCount++;
                }
            }
            else
            {
                cout << "Skipped line " << lineNo << ": " << error << endl;
            }
        }

        file.close();
        cout << count << " events loaded from " << filename << endl;
        return count;
    }

    int readResources(const string &filename, int ids[], int caps[], int maxCount)
    {
        ifstream file(filename.c_str());
        if (!file.is_open())
        {
            cout << "Could not open " << filename << endl;
            return 0;
        }

        int count = 0;
        int id, cap;
        while (count < maxCount && file >> id >> cap)
        {
            if (id <= 0 || cap < 1 || cap > 7)
            {
                cout << "Skipped invalid resource: " << id << " " << cap << endl;
            }
            else
            {
                ids[count] = id;
                caps[count] = cap;
                count++;
            }
        }
        file.close();
        return count;
    }
};

bool higher(const Patient &a, const Patient &b, Strategy s)
{

    if (s == FIFO)
    {
        if (a.arrival != b.arrival)
            return a.arrival < b.arrival;
        return a.id < b.id;
    }


    if (s == SEVERITY_ONLY)
    {
        if (a.severity != b.severity)
            return a.severity < b.severity;
        if (a.arrival != b.arrival)
            return a.arrival < b.arrival;
        return a.id < b.id;
    }


    int tierA = tier(a.severity);
    int tierB = tier(b.severity);

    if (tierA != tierB)
        return tierA < tierB;

    if (tierA == 2 && a.due != b.due)
        return a.due < b.due;

    if (a.arrival != b.arrival)
        return a.arrival < b.arrival;
    return a.id < b.id;
}


class PatientHeap
{
private:
    static const int MAX_PATIENTS = 5000;
    Patient *heap[MAX_PATIENTS];
    int heapSize;
    Strategy strategy;

    void swapPatients(int a, int b)
    {
        Patient *temp = heap[a];
        heap[a] = heap[b];
        heap[b] = temp;
        heap[a]->heapPos = a;
        heap[b]->heapPos = b;
    }

    void moveDown(int pos)
    {
        while (true)
        {
            int left = 2 * pos + 1;
            int right = 2 * pos + 2;
            int best = pos;

            if (left < heapSize && higher(*heap[left], *heap[best], strategy))
                best = left;

            if (right < heapSize && higher(*heap[right], *heap[best], strategy))
                best = right;

            if (best == pos)
                break;
            swapPatients(pos, best);
            pos = best;
        }
    }

public:
    PatientHeap(Strategy s = PROPOSED)
    {
        heapSize = 0;
        strategy = s;
    }

    bool empty()
    {
        return heapSize == 0;
    }

    int size()
    {
        return heapSize;
    }

    void insert(Patient *p)
    {
        if (p == NULL || heapSize >= MAX_PATIENTS)
            return;
        heap[heapSize] = p;
        p->heapPos = heapSize;
        moveUp(heapSize);
        heapSize++;
    }

    Patient *top()
    {
        if (empty())
            return NULL;
        return heap[0];
    }


    void moveUp(int pos)
    {
        while (pos > 0)
        {
            int parent = (pos - 1) / 2;
            if (!higher(*heap[pos], *heap[parent], strategy))
                break;
            swapPatients(pos, parent);
            pos = parent;
        }
    }

    void removeAt(int pos)
    {
        if (pos < 0 || pos >= heapSize)
            return;

        Patient *removed = heap[pos];
        heapSize--;

        if (pos != heapSize)
        {
            Patient *movedPatient = heap[heapSize];
            heap[pos] = movedPatient;
            movedPatient->heapPos = pos;
            moveUp(pos);
            moveDown(movedPatient->heapPos);
        }

        removed->heapPos = -1;
    }


    void update(Patient *p)
    {
        if (p == NULL || p->heapPos < 0 || p->heapPos >= heapSize)
            return;
        int pos = p->heapPos;
        moveUp(pos);
        moveDown(p->heapPos);
    }


    Patient *removeTop()
    {
        if (empty())
            return NULL;
        Patient *result = heap[0];
        removeAt(0);
        return result;
    }
};


void patientGetsWorse(Patient *p, int newSeverity, int currentTime,
                      PatientHeap &correctHeap)
{
    if (p == NULL)
        return;
    if (p->status != WAITING)
        return;
    if (newSeverity < 1 || newSeverity > 5)
        return;


    if (newSeverity >= p->severity)
        return;

    p->severity = newSeverity;
    int newDue = currentTime + allowedWait(newSeverity);


    if (newDue < p->due)
        p->due = newDue;

    correctHeap.update(p);
}


int findFree(Resource resources[], int count, Type type)
{
    for (int i = 0; i < count; i++)
    {
        if (resources[i].state == FREE &&
            canTreat(resources[i].capabilities, type))
        {
            return i;
        }
    }
    return -1;
}

int findById(Resource resources[], int count, int id)
{
    for (int i = 0; i < count; i++)
    {
        if (resources[i].id == id)
            return i;
    }
    return -1;
}

void doctorOn(Resource doctors[], int count, int id)
{
    int pos = findById(doctors, count, id);

    if (pos != -1)
    {
        doctors[pos].offPending = false;

        if (doctors[pos].state == OFF)
            doctors[pos].state = FREE;
    }
}

void doctorOff(Resource doctors[], int count, int id)
{
    int pos = findById(doctors, count, id);

    if (pos != -1)
    {
        if (doctors[pos].state == BUSY)
            doctors[pos].offPending = true;
        else
            doctors[pos].state = OFF;
    }
}

void roomOn(Resource rooms[], int count, int id)
{
    int pos = findById(rooms, count, id);

    if (pos != -1)
    {
        rooms[pos].offPending = false;

        if (rooms[pos].state == OFF)
            rooms[pos].state = FREE;
    }
}

void roomOff(Resource rooms[], int count, int id)
{
    int pos = findById(rooms, count, id);

    if (pos != -1)
    {
        if (rooms[pos].state == BUSY)
            rooms[pos].offPending = true;
        else
            rooms[pos].state = OFF;
    }
}

Assignment allocate(PatientHeap heaps[], Resource doctors[],
                    int doctorCount, Resource rooms[], int roomCount)
{
    Assignment a;
    a.patient = NULL;
    a.doctorId = -1;
    a.roomId = -1;

    Patient *best = NULL;
    int bestHeap = -1;
    int doctorPos = -1;
    int roomPos = -1;

    for (int i = 0; i < 3; i++)
    {
        if (heaps[i].empty())
            continue;

        Patient *p = heaps[i].top();

        if (p->status != WAITING)
            continue;

        int d = findFree(doctors, doctorCount, p->type);
        int r = findFree(rooms, roomCount, p->type);

        if (d == -1 || r == -1)
            continue;

        if (best == NULL || higher(*p, *best, PROPOSED))
        {
            best = p;
            bestHeap = i;
            doctorPos = d;
            roomPos = r;
        }
    }

    if (best == NULL)
        return a;

    heaps[bestHeap].removeTop();

    best->status = IN_TREATMENT;

    doctors[doctorPos].state = BUSY;
    rooms[roomPos].state = BUSY;

    a.patient = best;
    a.doctorId = doctors[doctorPos].id;
    a.roomId = rooms[roomPos].id;

    return a;
}


class CompletionHeap
{
private:
    vector<Completion> heap;

public:
    bool empty()
    {
        return heap.size() == 0;
    }

    void insert(Completion c)
    {
        heap.push_back(c);

        int i = heap.size() - 1;

        while (i > 0)
        {
            int parent = (i - 1) / 2;

            if (heap[parent].time <= heap[i].time)
                break;

            Completion temp = heap[parent];
            heap[parent] = heap[i];
            heap[i] = temp;

            i = parent;
        }
    }

    Completion top()
    {
        return heap[0];
    }

    Completion removeTop()
    {
        Completion result = heap[0];

        heap[0] = heap[heap.size() - 1];
        heap.pop_back();

        int i = 0;
        int n = heap.size();

        while (true)
        {
            int left = 2 * i + 1;
            int right = 2 * i + 2;
            int smallest = i;

            if (left < n &&
                heap[left].time < heap[smallest].time)
                smallest = left;

            if (right < n &&
                heap[right].time < heap[smallest].time)
                smallest = right;

            if (smallest == i)
                break;

            Completion temp = heap[i];
            heap[i] = heap[smallest];
            heap[smallest] = temp;

            i = smallest;
        }

        return result;
    }
};



int main()
{
    EventQueue events;
    FileReader reader;

    reader.readEvents("events.txt", events);

    Resource doctors[100];
    Resource rooms[100];

    int doctorIds[100], doctorCaps[100];
    int roomIds[100], roomCaps[100];

    int doctorCount = reader.readResources(
        "doctors.txt", doctorIds, doctorCaps, 100);

    int roomCount = reader.readResources(
        "rooms.txt", roomIds, roomCaps, 100);

    for (int i = 0; i < doctorCount; i++)
    {
        doctors[i].id = doctorIds[i];
        doctors[i].capabilities = doctorCaps[i];
        doctors[i].state = FREE;
        doctors[i].offPending = false;
        doctors[i].busyMinutes = 0;
    }

    for (int i = 0; i < roomCount; i++)
    {
        rooms[i].id = roomIds[i];
        rooms[i].capabilities = roomCaps[i];
        rooms[i].state = FREE;
        rooms[i].offPending = false;
        rooms[i].busyMinutes = 0;
    }

    AVLTree patientTree;

    PatientHeap heaps[3] = {
        PatientHeap(PROPOSED),
        PatientHeap(PROPOSED),
        PatientHeap(PROPOSED)
    };

    CompletionHeap completionHeap;

    vector<Patient *> patients;

    int currentTime = 0;

    while (!events.empty() || !completionHeap.empty())
    {
        int eventTime = 999999;
        int completionTime = 999999;

        if (!events.empty())
            eventTime = events.front().time;

        if (!completionHeap.empty())
            completionTime = completionHeap.top().time;

        if (eventTime < completionTime)
            currentTime = eventTime;
        else
            currentTime = completionTime;

        cout << "\nTime: " << currentTime << endl;



        while (!completionHeap.empty() &&
               completionHeap.top().time == currentTime)
        {
            Completion c = completionHeap.removeTop();

            Patient *p = c.patient;
            p->status = DONE;

            int d = findById(doctors, doctorCount, c.doctorId);
            int r = findById(rooms, roomCount, c.roomId);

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



        while (!events.empty() &&
               events.front().time == currentTime)
        {
            Event ev = events.front();
            events.dequeue();

            if (ev.kind == ARRIVE)
            {
                Patient p;

                p.id = ev.id;
                p.severity = ev.severity;
                p.arrival = ev.time;
                p.due = ev.time + allowedWait(ev.severity);
                p.duration = ev.duration;
                p.type = ev.type;
                p.status = WAITING;
                p.heapPos = -1;

                Patient *saved = patientTree.insert(p);

                if (saved != NULL)
                {
                    heaps[(int)saved->type].insert(saved);
                    patients.push_back(saved);

                    cout << "Patient " << saved->id
                         << " arrived." << endl;
                }
            }

            else if (ev.kind == DETERIORATE)
            {
                Patient *p = patientTree.find(ev.id);

                if (p != NULL && p->status == WAITING &&
                    ev.severity < p->severity)
                {
                    patientGetsWorse(
                        p, ev.severity, currentTime,
                        heaps[(int)p->type]);

                    cout << "Patient " << p->id
                         << " condition changed." << endl;
                }
            }

            else if (ev.kind == DOCTOR_ON)
            {
                doctorOn(doctors, doctorCount, ev.id);
            }

            else if (ev.kind == DOCTOR_OFF)
            {
                doctorOff(doctors, doctorCount, ev.id);
            }

            else if (ev.kind == ROOM_ON)
            {
                roomOn(rooms, roomCount, ev.id);
            }

            else if (ev.kind == ROOM_OFF)
            {
                roomOff(rooms, roomCount, ev.id);
            }
        }



        while (true)
        {
            Assignment a = allocate(
                heaps, doctors, doctorCount,
                rooms, roomCount);

            if (a.patient == NULL)
                break;

            Completion c;

            c.time = currentTime + a.patient->duration;
            c.doctorId = a.doctorId;
            c.roomId = a.roomId;
            c.patient = a.patient;

            completionHeap.insert(c);

            cout << "Patient " << a.patient->id
                 << " assigned to Doctor " << a.doctorId
                 << " and Room " << a.roomId << endl;
        }
    }



    int completed = 0;
    int waiting = 0;

    for (int i = 0; i < patients.size(); i++)
    {
        if (patients[i]->status == DONE)
            completed++;

        if (patients[i]->status == WAITING)
            waiting++;
    }

    cout << "\n========== FINAL RESULTS ==========" << endl;

    cout << "Total Patients: " << patients.size() << endl;
    cout << "Completed Patients: " << completed << endl;
    cout << "Waiting Patients: " << waiting << endl;

    cout << "\nDoctor Busy Minutes:" << endl;

    for (int i = 0; i < doctorCount; i++)
    {
        cout << "Doctor " << doctors[i].id << ": "
             << doctors[i].busyMinutes << endl;
    }

    cout << "\nRoom Busy Minutes:" << endl;

    for (int i = 0; i < roomCount; i++)
    {
        cout << "Room " << rooms[i].id << ": "
             << rooms[i].busyMinutes << endl;
    }

    return 0;
}
