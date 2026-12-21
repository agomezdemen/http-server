#ifndef THREAD_POOL_H
#define THREAD_POOL_H

#include <condition_variable>
#include <stop_token>
#include <cstddef>
#include <thread>
#include <memory>
#include <atomic>
#include <vector>
#include <mutex>
#include <queue>

#include "job.h"

namespace server::concurrency {

  class ThreadPool {
  private:
    struct Worker {
      
    };

  public:
  };

}

#endif
