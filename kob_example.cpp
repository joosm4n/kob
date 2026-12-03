
#define KOB_IMPL
#include "kob.hpp"

int main() {
    auto arr = kob::range<99>();
    printf("%s\n", kob::debug_str(arr).c_str());

    auto mapped = kob::map(arr, [](const auto& x) { return x * 2; }).collect();
    printf("%s\n", kob::debug_str(mapped).c_str());

    auto filtered =
        kob::filter(arr, [](const auto& x) { return x % 3 == 0; }).collect();
    printf("%s\n", kob::debug_str(filtered).c_str());

    for (auto [idx, val] : kob::enumerate(filtered)) {
        printf("[%lu] %d\n", idx, val);
    }
    return 0;
}
