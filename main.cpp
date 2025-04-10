#include <iostream>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <queue>
#include <string>
#include <atomic>

using namespace std;


struct Packet
{
    int id;
    string data;
};

mutex mtx;
condition_variable cv;
queue<Packet> buffer; // Shared buffer
atomic<bool> done{false};

// Function to process a packet
void process(const Packet& packet)
{
    cout << "Processing packet " << packet.id << ": " << packet.data << endl;
}


void writerThread()
{
    for (int i = 0; i < 3; ++i)
    {
        Packet packet = {i, "Packet data " + to_string(i)};

        {
            lock_guard<mutex> lock(mtx);
            buffer.push(packet);
            cout << "Writer: Pushed packet " << packet.id << endl;
        }

        cv.notify_one();
        this_thread::sleep_for(chrono::milliseconds(100));
    }
    
    done = true; 
    cv.notify_all();
}

void readerThread()
{
    while (!done || !buffer.empty()) {
        unique_lock<mutex> lock(mtx);
        cv.wait(lock, [] { return !buffer.empty() || done; });
        if (buffer.empty() && done) break;
        Packet packet = buffer.front();
        buffer.pop();
        process(packet); // Process the packet
        cout << "Reader: Popped packet " << packet.id << endl;
    }
}

int main()
{
    thread writer(writerThread);
    thread reader(readerThread);

    writer.join(); 
    reader.join(); 

    cout << "All packets processed." << endl;

    return 0;
}