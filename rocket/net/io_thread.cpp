#include <assert.h>
#include <pthread.h>
#include "rocket/common/log.h"
#include "rocket/common/util.h"
#include "rocket/net/io_thread.h"


namespace rocket {

IOThread::IOThread() {

    int rt = sem_init(&m_init_semaphore, 0, 0);
    assert(rt == 0);

    rt = sem_init(&m_start_semaphore, 0, 0);
    assert(rt == 0);

    pthread_create(&m_thread, NULL, IOThread::MAIN, this);

    sem_wait(&m_init_semaphore);

    DEBUGLOG("IOThread::IOThread() IO Thread [%ld] created successfully", m_thread);


}


IOThread::~IOThread() {
    m_event_loop->stop();
    sem_destroy(&m_init_semaphore);
    sem_destroy(&m_start_semaphore);

    pthread_join(m_thread, NULL);

    if (m_event_loop) {
        delete m_event_loop;
        m_event_loop = nullptr;
    }

}

void * IOThread::MAIN(void * arg) {
    IOThread * thread = static_cast<IOThread *>(arg);

    thread->m_event_loop = new EventLoop();
    thread->m_thread_id = getThreadId();

    sem_post(&thread->m_init_semaphore);

    INFOLOG("IOThread::MAIN() IO Thread [%d] created, wait start semaphore", thread->m_thread_id);

    sem_wait(&thread->m_start_semaphore);

    DEBUGLOG("IOThread::MAIN() IO Thread [%d] start loop", thread->m_thread_id);

    thread->m_event_loop->loop();

    DEBUGLOG("IOThread::MAIN() IO Thread [%d] exit loop", thread->m_thread_id);

    return nullptr;
}

void IOThread::start() {
    sem_post(&m_start_semaphore);
    INFOLOG("IOThread::start() IO Thread [%d] start", m_thread_id);
}

void IOThread::join() {
    pthread_join(m_thread, NULL);
    DEBUGLOG("IOThread::join() IO Thread [%d] exit", m_thread_id);
}

EventLoop * IOThread::getEventLoop() {
    return m_event_loop;
}



}