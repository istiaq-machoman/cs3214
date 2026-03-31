/*
g++ -fcoroutines -std=c++20 -Wall -Werror corodemo.cc
clang++ -std=c++20 -stdlib=libc++ -fcoroutines-ts -Wall -Werror corodemo.cc
*/

#include <concepts>
#include <coroutine>
#include <exception>
#include <iostream>
#include <vector>
#include "generator.h"

Generator<unsigned>
async_thread_fun(int k)
{
  for (unsigned i = 0; i < 3; i++) {
    std::cout << "thread " << k << " " << i << std::endl;
    co_yield i;
  }
}

int
main()
{
  std::vector<Generator<unsigned>> tasks;

  for (int i = 0; i < 5; i++) {
    tasks.emplace_back(async_thread_fun(i));
  }

  bool going = true;
  while (going) {
    going = false;
    for (int i = 0; i < tasks.size(); i++) {
      if (tasks[i]) {
        tasks[i]();
        going = true;
      }
    }
  }
}

