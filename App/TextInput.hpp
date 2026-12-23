#pragma once
#include <vector>
namespace TextInput {
void Install(void* handle);
void Uninstall();
std::vector<int> Take();
void Clear();
}
