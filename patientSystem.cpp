#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <iomanip>
#include <climits>
#include <algorithm>

using namespace std;

enum TreatmentType { GENERAL = 0, CARDIAC = 1, TRAUMA = 2 };
enum PatientStatus { WAITING, IN_TREATMENT, DONE };
enum Strategy { PROPOSED, FIFO, SEVERITY_ONLY };
enum ResourceState { FREE, BUSY, OFF };
enum EventType { ARRIVE, DETERIORATE, DOCTOR_ON, DOCTOR_OFF, ROOM_ON, ROOM_OFF };

struct Patient {
    int id;
    int severity;       
    int arrivalTime;
    int dueTime;
    int treatmentDuration;
    TreatmentType type;
    PatientStatus status;
    int heapPosition;

    Patient() {
        id = 0;
        severity = 5;
        arrivalTime = 0;
        dueTime = 0;
        treatmentDuration = 0;
        type = GENERAL;
        status = WAITING;
        heapPosition = -1;
    }
};

struct Resource {
    int id;
    int capabilities;   
    ResourceState state;
    bool offPending;
    int busyMinutes;

    Resource() {
        id = 0;
        capabilities = 0;
        state = FREE;
        offPending = false;
        busyMinutes = 0;
    }
};

struct Event {
    int time;
    EventType kind;
    int id;
    int severity;
    TreatmentType type;
    int duration;
};

struct Assignment {
    Patient* patient;
    int doctorIndex;
    int roomIndex;

    Assignment() {
        patient = NULL;
        doctorIndex = -1;
        roomIndex = -1;
    }
};

struct Completion {
    int time;
    int doctorIndex;
    int roomIndex;
    Patient* patient;
};

int allowedWait(int severity) {
    if (severity == 1) return 5;
    if (severity == 2) return 15;
    if (severity == 3) return 30;
    if (severity == 4) return 60;
    return 120;
}

string typeName(TreatmentType type) {
    if (type == GENERAL) return "GENERAL";
    if (type == CARDIAC) return "CARDIAC";
    return "TRAUMA";
}

string strategyName(Strategy strategy) {
    if (strategy == PROPOSED) return "Proposed";
    if (strategy == FIFO) return "FIFO";
    return "Severity-only";
}

bool canTreat(int capabilities, TreatmentType type) {
    int requiredBit = 1 << (int)type;
    if ((capabilities & requiredBit) != 0) return true;
    return false;
}

class AVLTree {
private:
    struct Node {
        Patient data;
        Node* left;
        Node* right;
        int height;

        Node(const Patient& patient) {
            data = patient;
            left = NULL;
            right = NULL;
            height = 1;
        }
    };

    Node* root;

    int nodeHeight(Node* node) {
        if (node == NULL) return 0;
        return node->height;
    }

    int maximum(int a, int b) {
        if (a > b) return a;
        return b;
    }

    int balanceFactor(Node* node) {
        if (node == NULL) return 0;
        return nodeHeight(node->left) - nodeHeight(node->right);
    }

    Node* rotateRight(Node* y) {
        Node* x = y->left;
        Node* middle = x->right;

        x->right = y;
        y->left = middle;

        y->height = 1 + maximum(nodeHeight(y->left), nodeHeight(y->right));
        x->height = 1 + maximum(nodeHeight(x->left), nodeHeight(x->right));

        return x;
    }

    Node* rotateLeft(Node* x) {
        Node* y = x->right;
        Node* middle = y->left;

        y->left = x;
        x->right = middle;

        x->height = 1 + maximum(nodeHeight(x->left), nodeHeight(x->right));
        y->height = 1 + maximum(nodeHeight(y->left), nodeHeight(y->right));

        return y;
    }

    Node* insertNode(Node* node, const Patient& patient) {
        if (node == NULL) return new Node(patient);

        if (patient.id < node->data.id) {
            node->left = insertNode(node->left, patient);
        } else if (patient.id > node->data.id) {
            node->right = insertNode(node->right, patient);
        } else {
            return node;
        }

        node->height = 1 + maximum(nodeHeight(node->left), nodeHeight(node->right));
        int balance = balanceFactor(node);

        if (balance > 1 && patient.id < node->left->data.id) {
            return rotateRight(node);
        }
        if (balance < -1 && patient.id > node->right->data.id) {
            return rotateLeft(node);
        }
        if (balance > 1 && patient.id > node->left->data.id) {
            node->left = rotateLeft(node->left);
            return rotateRight(node);
        }
        if (balance < -1 && patient.id < node->right->data.id) {
            node->right = rotateRight(node->right);
            return rotateLeft(node);
        }

        return node;
    }

    Patient* findNode(Node* node, int id) {
        if (node == NULL) return NULL;
        if (id == node->data.id) return &node->data;
        if (id < node->data.id) return findNode(node->left, id);
        return findNode(node->right, id);
    }

    void destroy(Node* node) {
        if (node == NULL) return;
        destroy(node->left);
        destroy(node->right);
        delete node;
    }

public:
    AVLTree() {
        root = NULL;
    }

    ~AVLTree() {
        destroy(root);
    }

    Patient* insert(const Patient& patient) {
        if (find(patient.id) != NULL) return NULL;
        root = insertNode(root, patient);
        return find(patient.id);
    }

    Patient* find(int id) {
        return findNode(root, id);
    }
};

class EventQueue {
private:
    struct Node {
        Event data;
        Node* next;
    };

    Node* frontNode;
    Node* rearNode;

public:
    EventQueue() {
        frontNode = NULL;
        rearNode = NULL;
    }

    ~EventQueue() {
        while (!empty()) dequeue();
    }

    bool empty() {
        if (frontNode == NULL) return true;
        return false;
    }

    void enqueue(const Event& event) {
        Node* newNode = new Node;
        newNode->data = event;
        newNode->next = NULL;

        if (rearNode == NULL) {
            frontNode = newNode;
            rearNode = newNode;
        } else {
            rearNode->next = newNode;
            rearNode = newNode;
        }
    }

    Event front() {
        return frontNode->data;
    }

    void dequeue() {
        if (frontNode == NULL) return;

        Node* oldFront = frontNode;
        frontNode = frontNode->next;

        if (frontNode == NULL) rearNode = NULL;
        delete oldFront;
    }
};

class PatientHeap {
private:
    vector<Patient*> items;
    Strategy strategy;

    bool hasHigherPriority(Patient* a, Patient* b) {
        if (strategy == FIFO) {
            if (a->arrivalTime != b->arrivalTime) {
                return a->arrivalTime < b->arrivalTime;
            }
            return a->id < b->id;
        }

        if (strategy == SEVERITY_ONLY) {
            if (a->severity != b->severity) {
                return a->severity < b->severity;
            }
            if (a->arrivalTime != b->arrivalTime) {
                return a->arrivalTime < b->arrivalTime;
            }
            return a->id < b->id;
        }

        
        int tierA = 2;
        int tierB = 2;

        if (a->severity == 1) tierA = 0;
        else if (a->severity == 2) tierA = 1;

        if (b->severity == 1) tierB = 0;
        else if (b->severity == 2) tierB = 1;

        if (tierA != tierB) return tierA < tierB;

        if (tierA == 2 && a->dueTime != b->dueTime) {
            return a->dueTime < b->dueTime;
        }

        if (a->arrivalTime != b->arrivalTime) {
            return a->arrivalTime < b->arrivalTime;
        }

        return a->id < b->id;
    }

    void swapItems(int first, int second) {
        Patient* temporary = items[first];
        items[first] = items[second];
        items[second] = temporary;

        items[first]->heapPosition = first;
        items[second]->heapPosition = second;
    }

    void moveUp(int position) {
        while (position > 0) {
            int parent = (position - 1) / 2;

            if (!hasHigherPriority(items[position], items[parent])) break;

            swapItems(position, parent);
            position = parent;
        }
    }

    void moveDown(int position) {
        int count = (int)items.size();

        while (true) {
            int left = 2 * position + 1;
            int right = 2 * position + 2;
            int best = position;

            if (left < count && hasHigherPriority(items[left], items[best])) {
                best = left;
            }

            if (right < count && hasHigherPriority(items[right], items[best])) {
                best = right;
            }

            if (best == position) break;

            swapItems(position, best);
            position = best;
        }
    }

public:
    PatientHeap(Strategy selectedStrategy) {
        strategy = selectedStrategy;
    }

    bool empty() {
        if (items.empty()) return true;
        return false;
    }

    Patient* top() {
        if (items.empty()) return NULL;
        return items[0];
    }

    void insert(Patient* patient) {
        if (patient == NULL) return;

        patient->heapPosition = (int)items.size();
        items.push_back(patient);
        moveUp((int)items.size() - 1);
    }

    void removeAt(int position) {
        if (position < 0 || position >= (int)items.size()) return;

        Patient* removed = items[position];
        int last = (int)items.size() - 1;

        if (position != last) {
            items[position] = items[last];
            items[position]->heapPosition = position;
        }

        items.pop_back();
        removed->heapPosition = -1;

        if (position < (int)items.size()) {
            moveUp(position);
            moveDown(items[position]->heapPosition);
        }
    }

    Patient* removeTop() {
        if (items.empty()) return NULL;
        Patient* answer = items[0];
        removeAt(0);
        return answer;
    }

    void update(Patient* patient) {
        if (patient == NULL) return;
        int position = patient->heapPosition;
        if (position < 0 || position >= (int)items.size()) return;

        moveUp(position);
        moveDown(patient->heapPosition);
    }
};

class CompletionHeap {
private:
    vector<Completion> items;

    void swapItems(int a, int b) {
        Completion temp = items[a];
        items[a] = items[b];
        items[b] = temp;
    }

public:
    bool empty() {
        if (items.empty()) return true;
        return false;
    }

    Completion top() {
        return items[0];
    }

    void insert(const Completion& completion) {
        items.push_back(completion);
        int position = (int)items.size() - 1;

        while (position > 0) {
            int parent = (position - 1) / 2;
            if (items[parent].time <= items[position].time) break;

            swapItems(parent, position);
            position = parent;
        }
    }

    Completion removeTop() {
        Completion answer = items[0];
        int last = (int)items.size() - 1;

        items[0] = items[last];
        items.pop_back();

        int position = 0;
        int count = (int)items.size();

        while (true) {
            int left = 2 * position + 1;
            int right = 2 * position + 2;
            int smallest = position;

            if (left < count && items[left].time < items[smallest].time) {
                smallest = left;
            }

            if (right < count && items[right].time < items[smallest].time) {
                smallest = right;
            }

            if (smallest == position) break;

            swapItems(position, smallest);
            position = smallest;
        }

        return answer;
    }
};

bool readType(const string& text, TreatmentType& type) {
    if (text == "GENERAL") {
        type = GENERAL;
        return true;
    }
    if (text == "CARDIAC") {
        type = CARDIAC;
        return true;
    }
    if (text == "TRAUMA") {
        type = TRAUMA;
        return true;
    }
    return false;
}

bool readEventKind(const string& text, EventType& kind) {
    if (text == "ARRIVE") kind = ARRIVE;
    else if (text == "DETERIORATE") kind = DETERIORATE;
    else if (text == "DOCTOR_ON") kind = DOCTOR_ON;
    else if (text == "DOCTOR_OFF") kind = DOCTOR_OFF;
    else if (text == "ROOM_ON") kind = ROOM_ON;
    else if (text == "ROOM_OFF") kind = ROOM_OFF;
    else return false;

    return true;
}

bool loadEvents(const string& fileName, vector<Event>& events) {
    ifstream input(fileName.c_str());

    if (!input.is_open()) {
        cout << "ERROR: Cannot open " << fileName << endl;
        return false;
    }

    string line;
    int lineNumber = 0;
    int previousTime = -1;

    while (getline(input, line)) {
        lineNumber++;

        if (line.empty()) continue;
        if (line[0] == '#') continue;

        istringstream row(line);
        Event event;
        string kindText;

        event.severity = 0;
        event.type = GENERAL;
        event.duration = 0;

        if (!(row >> event.time >> kindText >> event.id)) {
            cout << "Skipped invalid line " << lineNumber << endl;
            continue;
        }

        if (!readEventKind(kindText, event.kind)) {
            cout << "Skipped line " << lineNumber << ": unknown event" << endl;
            continue;
        }

        if (event.time < 0 || event.id <= 0 || event.time < previousTime) {
            cout << "Skipped line " << lineNumber << ": invalid time or ID/order" << endl;
            continue;
        }

        bool valid = true;

        if (event.kind == ARRIVE) {
            string typeText;

            if (!(row >> event.severity >> typeText >> event.duration)) {
                valid = false;
            } else if (event.severity < 1 || event.severity > 5) {
                valid = false;
            } else if (!readType(typeText, event.type)) {
                valid = false;
            } else if (event.duration <= 0) {
                valid = false;
            }
        } else if (event.kind == DETERIORATE) {
            if (!(row >> event.severity)) {
                valid = false;
            } else if (event.severity < 1 || event.severity > 5) {
                valid = false;
            }
        }

        if (valid) {
            events.push_back(event);
            previousTime = event.time;
        } else {
            cout << "Skipped invalid details on line " << lineNumber << endl;
        }
    }

    input.close();
    return true;
}

bool loadResources(const string& fileName, vector<Resource>& resources) {
    ifstream input(fileName.c_str());

    if (!input.is_open()) {
        cout << "ERROR: Cannot open " << fileName << endl;
        return false;
    }

    string line;
    while (getline(input, line)) {
        if (line.empty()) continue;
        if (line[0] == '#') continue;

        istringstream row(line);
        Resource resource;

        if (!(row >> resource.id >> resource.capabilities)) {
            cout << "Skipped invalid resource line in " << fileName << endl;
            continue;
        }

        if (resource.id <= 0 || resource.capabilities < 1 ||
            resource.capabilities > 7) {
            cout << "Skipped invalid resource in " << fileName << endl;
        } else {
            resource.state = FREE;
            resource.offPending = false;
            resource.busyMinutes = 0;
            resources.push_back(resource);
        }
    }

    input.close();
    return true;
}

int findResourceIndex(vector<Resource>& resources, int id) {
    for (int i = 0; i < (int)resources.size(); i++) {
        if (resources[i].id == id) return i;
    }
    return -1;
}

int findFreeResource(vector<Resource>& resources, TreatmentType type) {
    for (int i = 0; i < (int)resources.size(); i++) {
        if (resources[i].state == FREE &&
            canTreat(resources[i].capabilities, type)) {
            return i;
        }
    }
    return -1;
}

void switchResourceOn(vector<Resource>& resources, int id) {
    int position = findResourceIndex(resources, id);

    if (position == -1) {
        cout << "Resource " << id << " was not found." << endl;
        return;
    }

    resources[position].offPending = false;

    if (resources[position].state == OFF) {
        resources[position].state = FREE;
    }
}

void switchResourceOff(vector<Resource>& resources, int id) {
    int position = findResourceIndex(resources, id);

    if (position == -1) {
        cout << "Resource " << id << " was not found." << endl;
        return;
    }

    if (resources[position].state == BUSY) {
        resources[position].offPending = true;
        cout << "Resource " << id << " will go OFF after current treatment." << endl;
    } else {
        resources[position].state = OFF;
    }
}

void finishResourceUse(Resource& resource, int duration) {
    resource.busyMinutes += duration;

    if (resource.offPending) {
        resource.state = OFF;
    } else {
        resource.state = FREE;
    }

    resource.offPending = false;
}

void makePatientWorse(Patient* patient, int newSeverity,
                      int currentTime, PatientHeap& heap) {
    if (patient == NULL) return;
    if (patient->status != WAITING) return;
    if (newSeverity < 1 || newSeverity > 5) return;
    if (newSeverity >= patient->severity) return;

    patient->severity = newSeverity;

    int newDueTime = currentTime + allowedWait(newSeverity);
    if (newDueTime < patient->dueTime) {
        patient->dueTime = newDueTime;
    }

    heap.update(patient);
}

Assignment allocateNextPatient(PatientHeap heaps[3],
                               vector<Resource>& doctors,
                               vector<Resource>& rooms,
                               Strategy strategy) {
    Assignment answer;

    Patient* bestPatient = NULL;
    int bestHeap = -1;
    int bestDoctor = -1;
    int bestRoom = -1;

    for (int i = 0; i < 3; i++) {
        Patient* candidate = heaps[i].top();

        if (candidate == NULL) continue;
        if (candidate->status != WAITING) continue;

        int doctorPosition = findFreeResource(doctors, candidate->type);
        int roomPosition = findFreeResource(rooms, candidate->type);

        if (doctorPosition == -1 || roomPosition == -1) continue;

        bool candidateIsBetter = false;

        if (bestPatient == NULL) {
            candidateIsBetter = true;
        } else if (strategy == FIFO) {
            if (candidate->arrivalTime < bestPatient->arrivalTime) {
                candidateIsBetter = true;
            } else if (candidate->arrivalTime == bestPatient->arrivalTime &&
                       candidate->id < bestPatient->id) {
                candidateIsBetter = true;
            }
        } else if (strategy == SEVERITY_ONLY) {
            if (candidate->severity < bestPatient->severity) {
                candidateIsBetter = true;
            } else if (candidate->severity == bestPatient->severity &&
                       candidate->arrivalTime < bestPatient->arrivalTime) {
                candidateIsBetter = true;
            }
        } else {
            int candidateTier = 2;
            int bestTier = 2;

            if (candidate->severity == 1) candidateTier = 0;
            else if (candidate->severity == 2) candidateTier = 1;

            if (bestPatient->severity == 1) bestTier = 0;
            else if (bestPatient->severity == 2) bestTier = 1;

            if (candidateTier < bestTier) {
                candidateIsBetter = true;
            } else if (candidateTier == bestTier) {
                if (candidateTier == 2 &&
                    candidate->dueTime < bestPatient->dueTime) {
                    candidateIsBetter = true;
                } else if ((candidateTier != 2 ||
                            candidate->dueTime == bestPatient->dueTime) &&
                           candidate->arrivalTime < bestPatient->arrivalTime) {
                    candidateIsBetter = true;
                }
            }
        }

        if (candidateIsBetter) {
            bestPatient = candidate;
            bestHeap = i;
            bestDoctor = doctorPosition;
            bestRoom = roomPosition;
        }
    }

    if (bestPatient == NULL) return answer;

    heaps[bestHeap].removeTop();
    bestPatient->status = IN_TREATMENT;

    doctors[bestDoctor].state = BUSY;
    rooms[bestRoom].state = BUSY;

    answer.patient = bestPatient;
    answer.doctorIndex = bestDoctor;
    answer.roomIndex = bestRoom;

    return answer;
}

struct Results {
    int totalPatients;
    int completedPatients;
    int waitingPatients;
    int totalWaitingMinutes;
    int maximumWaitingMinutes;
    int criticalPatientsStarted;
    int totalCriticalResponseMinutes;
    int patientsOverWaitLimit;
    int simulationEndTime;
    double doctorUtilization;
    double roomUtilization;

    Results() {
        totalPatients = 0;
        completedPatients = 0;
        waitingPatients = 0;
        totalWaitingMinutes = 0;
        maximumWaitingMinutes = 0;
        criticalPatientsStarted = 0;
        totalCriticalResponseMinutes = 0;
        patientsOverWaitLimit = 0;
        simulationEndTime = 0;
        doctorUtilization = 0.0;
        roomUtilization = 0.0;
    }
};

Results runSimulation(const vector<Event>& sourceEvents,
                      const vector<Resource>& sourceDoctors,
                      const vector<Resource>& sourceRooms,
                      Strategy strategy,
                      bool showDetailedLog) {
    EventQueue eventQueue;

    for (int i = 0; i < (int)sourceEvents.size(); i++) {
        eventQueue.enqueue(sourceEvents[i]);
    }

    vector<Resource> doctors = sourceDoctors;
    vector<Resource> rooms = sourceRooms;

    AVLTree patientTree;
    PatientHeap patientHeaps[3] = {
        PatientHeap(strategy),
        PatientHeap(strategy),
        PatientHeap(strategy)
    };

    CompletionHeap completionHeap;
    vector<Patient*> allPatients;

    Results results;
    int currentTime = 0;

    if (showDetailedLog) {
        cout << "\n========== " << strategyName(strategy) << " simulation ==========\n";
    }

    while (!eventQueue.empty() || !completionHeap.empty()) {
        int nextEventTime = INT_MAX;
        int nextCompletionTime = INT_MAX;

        if (!eventQueue.empty()) {
            nextEventTime = eventQueue.front().time;
        }

        if (!completionHeap.empty()) {
            nextCompletionTime = completionHeap.top().time;
        }

        if (nextEventTime < nextCompletionTime) {
            currentTime = nextEventTime;
        } else {
            currentTime = nextCompletionTime;
        }

        while (!completionHeap.empty() &&
               completionHeap.top().time == currentTime) {
            Completion completion = completionHeap.removeTop();
            Patient* patient = completion.patient;

            patient->status = DONE;
            finishResourceUse(doctors[completion.doctorIndex],
                              patient->treatmentDuration);
            finishResourceUse(rooms[completion.roomIndex],
                              patient->treatmentDuration);

            if (showDetailedLog) {
                cout << "Time " << currentTime << ": Patient "
                     << patient->id << " completed treatment.\n";
            }
        }

        while (!eventQueue.empty() && eventQueue.front().time == currentTime) {
            Event event = eventQueue.front();
            eventQueue.dequeue();

            if (event.kind == ARRIVE) {
                Patient newPatient;
                newPatient.id = event.id;
                newPatient.severity = event.severity;
                newPatient.arrivalTime = event.time;
                newPatient.dueTime = event.time + allowedWait(event.severity);
                newPatient.treatmentDuration = event.duration;
                newPatient.type = event.type;
                newPatient.status = WAITING;
                newPatient.heapPosition = -1;

                Patient* savedPatient = patientTree.insert(newPatient);

                if (savedPatient != NULL) {
                    patientHeaps[(int)savedPatient->type].insert(savedPatient);
                    allPatients.push_back(savedPatient);

                    if (showDetailedLog) {
                        cout << "Time " << currentTime << ": Patient "
                             << savedPatient->id << " arrived, severity "
                             << savedPatient->severity << ", type "
                             << typeName(savedPatient->type) << ".\n";
                    }
                } else if (showDetailedLog) {
                    cout << "Duplicate patient ID " << event.id
                         << " was ignored.\n";
                }
            } else if (event.kind == DETERIORATE) {
                Patient* patient = patientTree.find(event.id);

                if (patient != NULL && patient->status == WAITING &&
                    event.severity < patient->severity) {
                    makePatientWorse(patient, event.severity, currentTime,
                                     patientHeaps[(int)patient->type]);

                    if (showDetailedLog) {
                        cout << "Time " << currentTime << ": Patient "
                             << patient->id << " deteriorated to severity "
                             << patient->severity << ".\n";
                    }
                }
            } else if (event.kind == DOCTOR_ON) {
                switchResourceOn(doctors, event.id);
            } else if (event.kind == DOCTOR_OFF) {
                switchResourceOff(doctors, event.id);
            } else if (event.kind == ROOM_ON) {
                switchResourceOn(rooms, event.id);
            } else if (event.kind == ROOM_OFF) {
                switchResourceOff(rooms, event.id);
            }
        }

        while (true) {
            Assignment assignment = allocateNextPatient(
                patientHeaps, doctors, rooms, strategy);

            if (assignment.patient == NULL) break;

            Patient* patient = assignment.patient;
            int waitingTime = currentTime - patient->arrivalTime;

            results.totalWaitingMinutes += waitingTime;
            if (waitingTime > results.maximumWaitingMinutes) {
                results.maximumWaitingMinutes = waitingTime;
            }

            if (waitingTime > allowedWait(patient->severity)) {
                results.patientsOverWaitLimit++;
            }

            if (patient->severity == 1) {
                results.criticalPatientsStarted++;
                results.totalCriticalResponseMinutes += waitingTime;
            }

            Completion completion;
            completion.time = currentTime + patient->treatmentDuration;
            completion.doctorIndex = assignment.doctorIndex;
            completion.roomIndex = assignment.roomIndex;
            completion.patient = patient;

            completionHeap.insert(completion);

            if (showDetailedLog) {
                cout << "Time " << currentTime << ": Patient "
                     << patient->id << " assigned to Doctor "
                     << doctors[assignment.doctorIndex].id
                     << " and Room " << rooms[assignment.roomIndex].id
                     << ". Waiting time = " << waitingTime << " minutes.\n";
            }
        }
    }

    results.totalPatients = (int)allPatients.size();

    for (int i = 0; i < (int)allPatients.size(); i++) {
        if (allPatients[i]->status == DONE) {
            results.completedPatients++;
        } else if (allPatients[i]->status == WAITING) {
            results.waitingPatients++;

            int waitingTime = currentTime - allPatients[i]->arrivalTime;
            if (waitingTime > results.maximumWaitingMinutes) {
                results.maximumWaitingMinutes = waitingTime;
            }
            if (waitingTime > allowedWait(allPatients[i]->severity)) {
                results.patientsOverWaitLimit++;
            }
        }
    }

    results.simulationEndTime = currentTime;

    int totalDoctorBusy = 0;
    for (int i = 0; i < (int)doctors.size(); i++) {
        totalDoctorBusy += doctors[i].busyMinutes;
    }

    int totalRoomBusy = 0;
    for (int i = 0; i < (int)rooms.size(); i++) {
        totalRoomBusy += rooms[i].busyMinutes;
    }

    if (currentTime > 0 && !doctors.empty()) {
        double availableDoctorMinutes =
            (double)doctors.size() * (double)currentTime;
        results.doctorUtilization =
            100.0 * (double)totalDoctorBusy / availableDoctorMinutes;
    }

    if (currentTime > 0 && !rooms.empty()) {
        double availableRoomMinutes =
            (double)rooms.size() * (double)currentTime;
        results.roomUtilization =
            100.0 * (double)totalRoomBusy / availableRoomMinutes;
    }

    return results;
}

void printResults(const Results& results, Strategy strategy) {
    cout << "\n--- " << strategyName(strategy) << " results ---\n";
    cout << "Total patients: " << results.totalPatients << "\n";
    cout << "Completed patients: " << results.completedPatients << "\n";
    cout << "Still waiting: " << results.waitingPatients << "\n";

    double averageWaiting = 0.0;
    if (results.completedPatients > 0) {
        averageWaiting = (double)results.totalWaitingMinutes /
                         (double)results.completedPatients;
    }

    cout << fixed << setprecision(2);
    cout << "Average waiting time of assigned patients: "
         << averageWaiting << " minutes\n";
    cout << "Maximum waiting time: "
         << results.maximumWaitingMinutes << " minutes\n";

    double averageCriticalResponse = 0.0;
    if (results.criticalPatientsStarted > 0) {
        averageCriticalResponse =
            (double)results.totalCriticalResponseMinutes /
            (double)results.criticalPatientsStarted;
    }

    cout << "Average critical-patient response time: "
         << averageCriticalResponse << " minutes\n";
    cout << "Patients exceeding waiting limit: "
         << results.patientsOverWaitLimit << "\n";
    cout << "Doctor utilization: "
         << results.doctorUtilization << "%\n";
    cout << "Room utilization: "
         << results.roomUtilization << "%\n";
    cout << "Simulation end time: "
         << results.simulationEndTime << " minutes\n";
}

int main() {
    vector<Event> events;
    vector<Resource> doctors;
    vector<Resource> rooms;

    cout << "Hospital Emergency Department Patient Flow System\n";
    cout << "Loading input files...\n";

    if (!loadEvents("events.txt", events)) {
        cout << "Please place events.txt in the program folder.\n";
        return 1;
    }

    if (!loadResources("doctors.txt", doctors)) {
        cout << "Please place doctors.txt in the program folder.\n";
        return 1;
    }

    if (!loadResources("rooms.txt", rooms)) {
        cout << "Please place rooms.txt in the program folder.\n";
        return 1;
    }

    if (doctors.empty() || rooms.empty()) {
        cout << "At least one doctor and one room are required.\n";
        return 1;
    }

    cout << "Events loaded: " << events.size() << "\n";
    cout << "Doctors loaded: " << doctors.size() << "\n";
    cout << "Rooms loaded: " << rooms.size() << "\n";

    Results proposed = runSimulation(events, doctors, rooms, PROPOSED, true);
    printResults(proposed, PROPOSED);

    Results fifo = runSimulation(events, doctors, rooms, FIFO, false);
    printResults(fifo, FIFO);

    Results severity = runSimulation(events, doctors, rooms, SEVERITY_ONLY, false);
    printResults(severity, SEVERITY_ONLY);

    cout << "\n========== COMPARATIVE EVALUATION ==========\n";
    cout << "All three strategies used the same input files.\n";
    cout << "Compare average waiting, maximum waiting, critical response,\n";
    cout << "patients over the waiting limit, and resource utilization.\n";

    cout << "\nNote: Utilization is calculated as total busy minutes divided by\n";
    cout << "number of resources multiplied by the simulation duration.\n";

    return 0;
}
