
#include <iostream>
#include <pthread.h>
#include <unistd.h> 


class Event {
public:
    int id;
    std::string payload;

    Event(int eventId, const std::string& text) : id(eventId), payload(text) {}
};


class Monitor {
private:
    pthread_mutex_t mutex;
    pthread_cond_t condition;
    bool ready; 
    bool stopping;
    Event* data;

public:
    Monitor() : ready(false), stopping(false), data(nullptr) {

        pthread_mutex_init(&mutex, nullptr);
        pthread_cond_init(&condition, nullptr);
    }

    ~Monitor() {

        pthread_mutex_destroy(&mutex);
        pthread_cond_destroy(&condition);
    }


    bool provide(Event* newEvent) {
        pthread_mutex_lock(&mutex); 
        if (stopping) {
            pthread_mutex_unlock(&mutex);
            delete newEvent;
            return false;
        }

  
        if (ready) {
            pthread_mutex_unlock(&mutex);
            return false; 
        }

 
        data = newEvent;
        ready = true;


        std::cout << "[Поставщик] Отправлено событие #" << data->id
                  << " (" << data->payload << ")" << std::endl;


        pthread_cond_signal(&condition);

        pthread_mutex_unlock(&mutex); 
        return true;
    }


    Event* consume() {
        pthread_mutex_lock(&mutex); 

        while (!ready && !stopping) {

            pthread_cond_wait(&condition, &mutex);
        }

        if (stopping && !ready) {
            pthread_mutex_unlock(&mutex);
            return nullptr;
        }


        Event* receivedEvent = data;
        data = nullptr;
        ready = false;


        std::cout << "[Потребитель] Получено и обработано событие #" << receivedEvent->id
                  << " (" << receivedEvent->payload << ")\n" << std::endl;

        pthread_mutex_unlock(&mutex);
        return receivedEvent;
    }


    void stop() {
        pthread_mutex_lock(&mutex);
        stopping = true;
    
        pthread_cond_broadcast(&condition);
        pthread_mutex_unlock(&mutex);
    }

    bool isStopping() {
        pthread_mutex_lock(&mutex);
        bool state = stopping;
        pthread_mutex_unlock(&mutex);
        return state;
    }
};


void* producerThread(void* arg) {
    Monitor* monitor = static_cast<Monitor*>(arg);
    int counter = 1;

    while (!monitor->isStopping()) {
        sleep(1); 

        if (monitor->isStopping()) break;


        Event* event = new Event(counter, "Полезная нагрузка");

        if (monitor->provide(event)) {
            counter++;
        } else {
            delete event;
        }
    }
    return nullptr;
}


void* consumerThread(void* arg) {
    Monitor* monitor = static_cast<Monitor*>(arg);

    while (true) {
        Event* event = monitor->consume();

        if (event == nullptr) {
            break;
        }


        delete event;
    }
    return nullptr;
}

int main() {
    Monitor monitor;
    pthread_t prodTid, consTid;

    std::cout << "Запуск потоков. Нажмите Enter для корректного завершения...\n" << std::endl;


    pthread_create(&consTid, nullptr, consumerThread, &monitor);
    pthread_create(&prodTid, nullptr, producerThread, &monitor);

   
    std::cin.get();

    std::cout << "Остановка монитора..." << std::endl;
    monitor.stop();

    pthread_join(prodTid, nullptr);
    pthread_join(consTid, nullptr);

    std::cout << "Программа успешно завершена." << std::endl;
    return 0;
}
