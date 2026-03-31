#include <bits/stdc++.h>
#include <pthread.h>

struct account {
    int balance;
    std::mutex mutex;
};

int
main()
{
    account alice = { 1000000 };
    account bob = { 1000000 };

    auto transfer_thread = [](account &from, account &to, 
                              int n, int amount) 
    {
        for (int i = 0; i < n; i++) {
            std::scoped_lock lock { from.mutex, to.mutex };
            if (from.balance >= amount) {
                from.balance -= amount;
                to.balance += amount;
            }
        }
    };

    printf("total balance before %d\n", alice.balance + bob.balance);
    std::thread s { transfer_thread, std::ref(alice), std::ref(bob), 100000, 10 };
    std::thread t { transfer_thread, std::ref(bob), std::ref(alice), 100000, 10 };
    s.join();
    t.join();
    printf("alice.balance %d bob.balance %d\n", alice.balance, bob.balance);
    printf("total balance after %d\n", alice.balance + bob.balance);
    return 0;
}
