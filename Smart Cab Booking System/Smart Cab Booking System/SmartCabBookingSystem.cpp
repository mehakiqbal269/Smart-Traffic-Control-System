#include <iostream>
#include <queue>
#include <stack>
#include <vector>
#include <fstream>
#include <limits>
#include <iomanip>
#include <string>
#include <algorithm>
using namespace std;

/* =================== CONSTANTS =================== */
const int CITY_COUNT = 6;
string cities[CITY_COUNT] = {
    "Sahiwal", "Lahore", "Multan", "Faisalabad", "Karachi", "Islamabad"
};

double graph[CITY_COUNT][CITY_COUNT] = {
    {0,180,200,220,950,410},
    {180,0,340,190,1020,290},
    {200,340,0,480,890,600},
    {220,190,480,0,1100,320},
    {950,1020,890,1100,0,1400},
    {410,290,600,320,1400,0}
};

/* =================== STRUCTURES =================== */
struct Booking {
    string passenger;
    int pickup, drop;
    double fare;
    bool vip;
};

struct CompletedRide {
    string passenger;
    string driver;
    string payment;
    double fare;
    CompletedRide* next;
};

struct Driver {
    string name;
    string car;
    double rating;
    int currentCity;
    bool available;
};

struct DriverNode {
    Driver data;
    DriverNode* left;
    DriverNode* right;
    int height;
};

/* =================== GLOBAL DATA STRUCTURES =================== */
struct BookingCompare {
    bool operator()(Booking const& b1, Booking const& b2) {
        return b1.vip < b2.vip; // VIP first
    }
};

priority_queue<Booking, vector<Booking>, BookingCompare> pendingQueue;
stack<string> cancelledStack;
stack<CompletedRide> undoStack;
CompletedRide* completedHead = nullptr;
DriverNode* driverRoot = nullptr;

/* =================== AVL TREE FUNCTIONS =================== */
int height(DriverNode* n) { return n ? n->height : 0; }
int balance(DriverNode* n) { return n ? height(n->left) - height(n->right) : 0; }

DriverNode* rightRotate(DriverNode* y) {
    DriverNode* x=y->left; DriverNode* T2=x->right;
    x->right=y; y->left=T2;
    y->height=max(height(y->left),height(y->right))+1;
    x->height=max(height(x->left),height(x->right))+1;
    return x;
}

DriverNode* leftRotate(DriverNode* x) {
    DriverNode* y=x->right; DriverNode* T2=y->left;
    y->left=x; x->right=T2;
    x->height=max(height(x->left),height(x->right))+1;
    y->height=max(height(y->left),height(y->right))+1;
    return y;
}

DriverNode* insertDriver(DriverNode* root, Driver d) {
    if(!root) return new DriverNode{d,nullptr,nullptr,1};
    if(d.rating < root->data.rating) root->left = insertDriver(root->left,d);
    else root->right = insertDriver(root->right,d);
    root->height = 1 + max(height(root->left),height(root->right));
    int b = balance(root);
    if(b > 1 && d.rating < root->left->data.rating) return rightRotate(root);
    if(b < -1 && d.rating > root->right->data.rating) return leftRotate(root);
    if(b > 1 && d.rating > root->left->data.rating) { root->left = leftRotate(root->left); return rightRotate(root);}
    if(b < -1 && d.rating < root->right->data.rating) { root->right = rightRotate(root->right); return leftRotate(root);}
    return root;
}

/* =================== FILE HANDLING =================== */
void saveDrivers(DriverNode* root, ofstream &ofs){
    if(!root) return;
    saveDrivers(root->left, ofs);
    ofs << root->data.name << "|" << root->data.car << "|" << root->data.rating
        << "|" << root->data.currentCity << "|" << root->data.available << "\n";
    saveDrivers(root->right, ofs);
}

void saveAllDrivers() {
    ofstream ofs("drivers.txt");
    if(!ofs){ cout<<"Error saving drivers.\n"; return;}
    saveDrivers(driverRoot, ofs);
    ofs.close();
}

void saveCompletedRides() {
    ofstream ofs("completed.txt");
    CompletedRide* t=completedHead;
    while(t){
        ofs << t->passenger << "|" << t->driver << "|" << t->fare << "|" << t->payment << "\n";
        t=t->next;
    }
    ofs.close();
}

void saveCancelledRides() {
    ofstream ofs("cancelled.txt");
    stack<string> tmp=cancelledStack;
    while(!tmp.empty()){ ofs << tmp.top() << "\n"; tmp.pop(); }
    ofs.close();
}

void savePendingQueue() {
    ofstream ofs("queue.txt");
    priority_queue<Booking, vector<Booking>, BookingCompare> tmp=pendingQueue;
    while(!tmp.empty()){
        Booking b=tmp.top(); tmp.pop();
        ofs << b.passenger << "|" << b.pickup << "|" << b.drop << "|" << b.fare << "|" << b.vip << "\n";
    }
    ofs.close();
}

DriverNode* loadDrivers() {
    ifstream ifs("drivers.txt"); if(!ifs) return nullptr;
    DriverNode* root=nullptr; string line;
    while(getline(ifs,line)){
        if(line.empty()) continue;
        size_t pos1=line.find('|');
        size_t pos2=line.find('|',pos1+1);
        size_t pos3=line.find('|',pos2+1);
        size_t pos4=line.find('|',pos3+1);
        Driver d;
        d.name=line.substr(0,pos1);
        d.car=line.substr(pos1+1,pos2-pos1-1);
        d.rating=stod(line.substr(pos2+1,pos3-pos2-1));
        d.currentCity=stoi(line.substr(pos3+1,pos4-pos3-1));
        d.available=(line.substr(pos4+1)=="1");
        root=insertDriver(root,d);
    }
    ifs.close();
    return root;
}

void loadCompletedRides() {
    ifstream ifs("completed.txt"); if(!ifs) return;
    completedHead=nullptr; string line;
    while(getline(ifs,line)){
        if(line.empty()) continue;
        size_t pos1=line.find('|');
        size_t pos2=line.find('|',pos1+1);
        size_t pos3=line.find('|',pos2+1);
        CompletedRide* node=new CompletedRide;
        node->passenger=line.substr(0,pos1);
        node->driver=line.substr(pos1+1,pos2-pos1-1);
        node->fare=stod(line.substr(pos2+1,pos3-pos2-1));
        node->payment=line.substr(pos3+1);
        node->next=completedHead;
        completedHead=node;
    }
    ifs.close();
}

void loadCancelledRides() {
    ifstream ifs("cancelled.txt"); if(!ifs) return;
    cancelledStack=stack<string>();
    vector<string> tmp; string line;
    while(getline(ifs,line)) if(!line.empty()) tmp.push_back(line);
    for(int i=tmp.size()-1;i>=0;i--) cancelledStack.push(tmp[i]);
    ifs.close();
}

void loadPendingQueue() {
    ifstream ifs("queue.txt"); if(!ifs) return;
    priority_queue<Booking, vector<Booking>, BookingCompare> tmpQueue;
    string line;
    while(getline(ifs,line)){
        if(line.empty()) continue;
        Booking b;
        size_t pos1=line.find('|'); size_t pos2=line.find('|',pos1+1);
        size_t pos3=line.find('|',pos2+1); size_t pos4=line.find('|',pos3+1);
        b.passenger=line.substr(0,pos1);
        b.pickup=stoi(line.substr(pos1+1,pos2-pos1-1));
        b.drop=stoi(line.substr(pos2+1,pos3-pos2-1));
        b.fare=stod(line.substr(pos3+1,pos4-pos3-1));
        b.vip=(line.substr(pos4+1)=="1");
        tmpQueue.push(b);
    }
    pendingQueue=tmpQueue; ifs.close();
}

/* =================== AVL TREE HELPERS =================== */
void showDrivers(DriverNode* root){
    if(!root) return;
    showDrivers(root->left);
    cout << root->data.name << " | Car: " << root->data.car << " | Rating: " << root->data.rating
         << " | City: " << cities[root->data.currentCity] << " | Status: " << (root->data.available?"Available":"Busy") << endl;
    showDrivers(root->right);
}

/* =================== DIJKSTRA =================== */
double dijkstra(int src,int dest,vector<int>& path){
    vector<double> dist(CITY_COUNT, numeric_limits<double>::max());
    vector<int> parent(CITY_COUNT, -1);
    vector<bool> visited(CITY_COUNT, false);
    dist[src] = 0;
    for(int i=0;i<CITY_COUNT;i++){
        int u=-1;
        for(int j=0;j<CITY_COUNT;j++)
            if(!visited[j] && (u==-1 || dist[j]<dist[u])) u=j;
        if(u==-1) break;
        visited[u]=true;
        for(int v=0;v<CITY_COUNT;v++)
            if(graph[u][v]>0 && dist[u]+graph[u][v]<dist[v]){
                dist[v]=dist[u]+graph[u][v]; parent[v]=u;
            }
    }
    path.clear(); int cur=dest;
    while(cur!=-1){ path.push_back(cur); cur=parent[cur]; }
    reverse(path.begin(), path.end());
    return dist[dest];
}

double calculateFare(double distance){ return 200+distance*20; }

/* =================== PAYMENT =================== */
string processPayment(double fare){
    int choice;
    cout<<"\nPayment Amount: Rs."<<fixed<<setprecision(0)<<fare<<endl;
    cout<<"Select Payment Method:\n1. Cash\n2. Card\n3. Wallet\n4. Bank Transfer\nChoose: "; cin>>choice;
    string payment;
    switch(choice){
        case 2: { string card; cout<<"Enter last 4 digits of card: "; cin>>card; cout<<"Card Paid.\n"; payment="Card"; break;}
        case 3: { string wallet; cout<<"Enter Wallet ID: "; cin>>wallet; cout<<"Wallet Paid.\n"; payment="Wallet"; break;}
        case 4: { string bank; cout<<"Enter Bank Ref: "; cin>>bank; cout<<"Bank Paid.\n"; payment="Bank"; break;}
        default: cout<<"Cash Selected.\n"; payment="Cash";
    }
    return payment;
}

/* =================== DRIVER SEARCH (Nearest + Rating) =================== */
DriverNode* findBestDriver(DriverNode* root, int pickupCity){
    // First try pickup city
    DriverNode* bestInCity = nullptr;
    stack<DriverNode*> s; s.push(root);
    while(!s.empty()){
        DriverNode* cur = s.top(); s.pop();
        if(!cur) continue;
        if(cur->data.available && cur->data.currentCity == pickupCity){
            if(!bestInCity || cur->data.rating>bestInCity->data.rating) bestInCity=cur;
        }
        s.push(cur->left); s.push(cur->right);
    }
    if(bestInCity) return bestInCity;

    // If none in city, find nearest driver by graph distances
    vector<double> dist(CITY_COUNT, numeric_limits<double>::max());
    vector<DriverNode*> candidates;
    stack<DriverNode*> st; st.push(root);
    while(!st.empty()){
        DriverNode* cur = st.top(); st.pop();
        if(!cur) continue;
        if(cur->data.available) candidates.push_back(cur);
        st.push(cur->left); st.push(cur->right);
    }
    DriverNode* nearest=nullptr; double bestScore = numeric_limits<double>::max();
    for(auto d: candidates){
        double distance = graph[d->data.currentCity][pickupCity];
        double score = distance - d->data.rating*10; // weight rating higher
        if(score<bestScore){ bestScore=score; nearest=d; }
    }
    return nearest;
}

/* =================== CORE FUNCTIONS =================== */
void showCities(){ for(int i=0;i<CITY_COUNT;i++) cout<<i<<". "<<cities[i]<<endl; }

void bookCab(){
    Booking b;
    cout<<"\nPassenger Name: "; cin>>b.passenger;
    cout<<"Is VIP? (1=Yes,0=No): "; cin>>b.vip;
    showCities();
    cout<<"Select Pickup City: "; cin>>b.pickup;
    cout<<"Select Drop City: "; cin>>b.drop;
    if(b.pickup==b.drop || b.pickup<0 || b.drop<0 || b.pickup>=CITY_COUNT || b.drop>=CITY_COUNT){ cout<<"Invalid city selection.\n"; return;}
    vector<int> path;
    double dist=dijkstra(b.pickup,b.drop,path);
    b.fare=calculateFare(dist);
    pendingQueue.push(b);
    cout<<"\nBooking Successful. Route: ";
    for(int i=0;i<path.size();i++){ cout<<cities[path[i]]; if(i+1<path.size()) cout<<" -> "; }
    cout<<"\nEstimated Fare: Rs."<<fixed<<setprecision(0)<<b.fare<<endl;
    savePendingQueue();
}

void assignDriver(){
    if(pendingQueue.empty()){ cout<<"No pending bookings.\n"; return;}
    Booking b=pendingQueue.top(); pendingQueue.pop();
    DriverNode* drv = findBestDriver(driverRoot,b.pickup);
    if(!drv){ cout<<"No available drivers at all.\n"; pendingQueue.push(b); return;}
    drv->data.available=false;
    string payment=processPayment(b.fare);
    CompletedRide ride{b.passenger, drv->data.name + " (" + drv->data.car + ")", payment, b.fare, nullptr};
    undoStack.push(ride);
    CompletedRide* node = new CompletedRide{ride};
    node->next=completedHead; completedHead=node;
    drv->data.currentCity=b.drop;
    cout<<"\nDriver Assigned Successfully: "<<drv->data.name<<" | Car: "<<drv->data.car<<endl;
    saveAllDrivers(); saveCompletedRides(); savePendingQueue();
}

void undoLastRide(){
    if(undoStack.empty()){ cout<<"No ride to undo.\n"; return;}
    CompletedRide last=undoStack.top(); undoStack.pop();
    CompletedRide* temp=completedHead; completedHead=completedHead->next; delete temp;
    stack<DriverNode*> st; st.push(driverRoot);
    while(!st.empty()){
        DriverNode* cur = st.top(); st.pop();
        if(!cur) continue;
        if(last.driver.find(cur->data.name)!=string::npos){ cur->data.available=true; break;}
        st.push(cur->left); st.push(cur->right);
    }
    cout<<"Last ride undone.\n"; saveAllDrivers(); saveCompletedRides();
}

void cancelBooking(){
    if(pendingQueue.empty()){ cout<<"No bookings to cancel.\n"; return;}
    Booking b=pendingQueue.top(); pendingQueue.pop();
    cancelledStack.push(b.passenger);
    cout<<"Booking cancelled.\n"; saveCancelledRides(); savePendingQueue();
}

void showCompleted(){
    if(!completedHead){ cout<<"No completed rides.\n"; return;}
    CompletedRide* t=completedHead;
    while(t){ cout<<t->passenger<<" | Driver: "<<t->driver<<" | Fare: Rs."<<t->fare<<" | Payment: "<<t->payment<<endl; t=t->next;}
}

void showPendingBookings(){
    if(pendingQueue.empty()){ cout<<"No pending bookings.\n"; return;}
    priority_queue<Booking, vector<Booking>, BookingCompare> tmp=pendingQueue;
    while(!tmp.empty()){
        Booking b=tmp.top(); tmp.pop();
        cout<<"Passenger: "<<b.passenger<<" | Pickup: "<<cities[b.pickup]<<" | Drop: "<<cities[b.drop]<<" | VIP: "<<(b.vip?"Yes":"No")<<" | Fare: Rs."<<b.fare<<endl;
    }
}

void showCancelledBookings(){
    if(cancelledStack.empty()){ cout<<"No cancelled bookings.\n"; return;}
    stack<string> tmp=cancelledStack;
    cout<<"Cancelled Bookings:\n";
    while(!tmp.empty()){ cout<<tmp.top()<<endl; tmp.pop(); }
}

/* =================== MAIN =================== */
int main(){
    driverRoot = loadDrivers();
    loadCompletedRides(); loadCancelledRides(); loadPendingQueue();
    if(!driverRoot){
        driverRoot = insertDriver(driverRoot, {"Ali","Corolla",4.9,0,true});
        driverRoot = insertDriver(driverRoot, {"Ahmed","City",4.8,1,true});
        driverRoot = insertDriver(driverRoot, {"Sara","Alto",4.7,2,true});
        driverRoot = insertDriver(driverRoot, {"Bilal","Suzuki",4.6,3,true});
        driverRoot = insertDriver(driverRoot, {"Hina","Civic",4.5,4,true});
        driverRoot = insertDriver(driverRoot, {"Zain","Vitz",4.4,5,true});
        saveAllDrivers();
    }

    int choice;
    do{
        cout << "=====================================\n";
        cout << "         SMART CAB SYSTEM            \n";
        cout << "=====================================\n";
        cout << "1. Book a Cab\n2. Assign Driver\n3. Cancel Next Booking\n4. Undo Last Ride\n5. Show Drivers\n6. Show Pending Bookings\n7. Show Completed Rides\n8. Show Cancelled Rides\n9. Exit\n";
        cout << "Enter your choice: "; cin>>choice;
        switch(choice){
            case 1: bookCab(); break;
            case 2: assignDriver(); break;
            case 3: cancelBooking(); break;
            case 4: undoLastRide(); break;
            case 5: showDrivers(driverRoot); break;
            case 6: showPendingBookings(); break;
            case 7: showCompleted(); break;
            case 8: showCancelledBookings(); break;
        }
    }while(choice!=9);
    cout<<"Exiting...\n";
    return 0;
}