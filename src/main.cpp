#include <iostream>
#include <string>
#include "ui/menu.hpp"
#include "data/SharedData.hpp"
#include "data/Storage.hpp"
int main()
{
    auto& sharedData = hotel::data::GetSharedData();

    hotel::storage::Storage storage;

    std::string error = "Truy cap that bai";

    // Nap du lieu
    if (!storage.Load(sharedData, error))
    {
        std::cerr << error << '\n';
        return 1;
    }

    // Chay chuong trinh
    MainMenu();

    // Luu du lieu
    if (!storage.Save(sharedData, error))
    {
        std::cerr << error << '\n';
        return 1;
    }
    
    return 0;
}