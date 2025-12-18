#include <chrono>
#include <iostream>
#include <random>
#include "TrafficLight.h"

template <typename T>
T MessageQueue<T>::receive()
{
    std::unique_lock<std::mutex> lock(_mutex);
    _condition.wait(lock, [this] { return !_queue.empty(); });
    T message = std::move(_queue.back());
    _queue.pop_back();
    return message;
}

template <typename T>
void MessageQueue<T>::send(T &&msg)
{
    std::lock_guard<std::mutex> lock(_mutex);
    _queue.push_back(std::move(msg));
    _condition.notify_one();
}

TrafficLight::TrafficLight()
{
    _currentPhase = TrafficLightPhase::red;
}

void TrafficLight::waitForGreen()
{
    while (_messages.receive() != TrafficLightPhase::green)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(1)); // reducing CPU load
    }
}

TrafficLightPhase TrafficLight::getCurrentPhase()
{
    return _currentPhase;
}

void TrafficLight::simulate()
{
    threads.emplace_back(std::thread(&TrafficLight::cycleThroughPhases, this));
}

// virtual function which is executed in a thread
void TrafficLight::cycleThroughPhases()
{

    // start the stopwatch
    std::chrono::high_resolution_clock::time_point t1 = std::chrono::high_resolution_clock::now();

    std::chrono::high_resolution_clock::time_point t2;
    double timePassed;
    
    // generate a random timeout
    std::random_device rd;
    std::mt19937 engine(rd());
    std::uniform_int_distribution<int> distribution(4000, 6000);
    int requiredTimeout = distribution(engine);
    
    while (true)
    {
        // calculating time between 2 loops
        t2 = std::chrono::high_resolution_clock::now();
        std::this_thread::sleep_for(std::chrono::milliseconds(1)); // reducing CPU load
        timePassed = std::chrono::duration_cast<std::chrono::milliseconds> (t2 - t1).count();
        
        if (timePassed >= requiredTimeout)
        {
            switch(_currentPhase)
            {
                case TrafficLightPhase::red :
                    _currentPhase = TrafficLightPhase::green;
                    break;
                case TrafficLightPhase::green :
                    _currentPhase = TrafficLightPhase::red;
                    break;
             }
             
             TrafficLightPhase phase = _currentPhase;
             _messages.send(std::move(phase));
             t1 = std::chrono::high_resolution_clock::now();
             
             std::random_device rd;
             std::mt19937 engine(rd());
             requiredTimeout = distribution(engine);
        }
    }
}