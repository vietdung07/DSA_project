#pragma once

#include <cmath>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>

namespace hotel
{
    namespace management
    {
        inline bool ReadText(const std::string &prompt, std::string &value)
        {
            std::cout << prompt;
            return static_cast<bool>(std::getline(std::cin, value));
        }

        inline bool ReadInteger(const std::string &prompt, int &value)
        {
            for (;;)
            {
                std::string line;
                if (!ReadText(prompt, line))
                    return false;
                std::istringstream input(line);
                char extra = '\0';
                if ((input >> value) && !(input >> extra))
                    return true;
                std::cout << "Gia tri phai la so nguyen hop le.\n";
            }
        }

        inline bool ReadNumber(const std::string &prompt, double &value)
        {
            for (;;)
            {
                std::string line;
                if (!ReadText(prompt, line))
                    return false;
                std::istringstream input(line);
                char extra = '\0';
                if ((input >> value) && !(input >> extra) && std::isfinite(value))
                    return true;
                std::cout << "Gia tri so khong hop le.\n";
            }
        }

        inline bool ReadConfirmation(const std::string &prompt, bool &answer)
        {
            for (;;)
            {
                std::string input;
                if (!ReadText(prompt + " (y/n): ", input))
                    return false;
                if (input == "y" || input == "Y")
                {
                    answer = true;
                    return true;
                }
                if (input == "n" || input == "N")
                {
                    answer = false;
                    return true;
                }
                std::cout << "Vui long nhap y hoac n.\n";
            }
        }

        inline bool IsValidDate(const std::string &date)
        {
            if (date.size() != 10 || date[4] != '-' || date[7] != '-')
                return false;
            for (std::size_t index = 0; index < date.size(); ++index)
            {
                if (index != 4 && index != 7 && (date[index] < '0' || date[index] > '9'))
                    return false;
            }

            const int year = (date[0] - '0') * 1000 + (date[1] - '0') * 100 +
                             (date[2] - '0') * 10 + (date[3] - '0');
            const int month = (date[5] - '0') * 10 + (date[6] - '0');
            const int day = (date[8] - '0') * 10 + (date[9] - '0');
            if (year < 1 || month < 1 || month > 12)
                return false;

            const bool leapYear = year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
            const int monthLengths[] = {31, leapYear ? 29 : 28, 31, 30, 31, 30,
                                        31, 31, 30, 31, 30, 31};
            return day >= 1 && day <= monthLengths[month - 1];
        }

        inline bool ReadDate(const std::string &prompt, std::string &date)
        {
            for (;;)
            {
                if (!ReadText(prompt + " (YYYY-MM-DD): ", date))
                    return false;
                if (IsValidDate(date))
                    return true;
                std::cout << "Ngay khong hop le; dung dinh dang YYYY-MM-DD.\n";
            }
        }

        inline std::string Today()
        {
            const std::time_t now = std::time(nullptr);
            std::tm localTime{};
#ifdef _WIN32
            localtime_s(&localTime, &now);
#else
            localtime_r(&now, &localTime);
#endif
            std::ostringstream result;
            result << std::setfill('0') << std::setw(4) << localTime.tm_year + 1900 << '-'
                   << std::setw(2) << localTime.tm_mon + 1 << '-'
                   << std::setw(2) << localTime.tm_mday;
            return result.str();
        }

        inline long long DateOrdinal(const std::string &date)
        {
            const int yearValue = (date[0] - '0') * 1000 + (date[1] - '0') * 100 +
                                  (date[2] - '0') * 10 + (date[3] - '0');
            const unsigned month = static_cast<unsigned>((date[5] - '0') * 10 + (date[6] - '0'));
            const unsigned day = static_cast<unsigned>((date[8] - '0') * 10 + (date[9] - '0'));
            const int year = yearValue - (month <= 2);
            const int era = (year >= 0 ? year : year - 399) / 400;
            const unsigned yearOfEra = static_cast<unsigned>(year - era * 400);
            const unsigned adjustedMonth = month > 2 ? month - 3 : month + 9;
            const unsigned dayOfYear = (153 * adjustedMonth + 2) / 5 + day - 1;
            const unsigned dayOfEra = yearOfEra * 365 + yearOfEra / 4 -
                                      yearOfEra / 100 + dayOfYear;
            return static_cast<long long>(era) * 146097 + dayOfEra;
        }

        inline long long NightsBetween(const std::string &checkIn, const std::string &checkOut)
        {
            return DateOrdinal(checkOut) - DateOrdinal(checkIn);
        }

        inline std::string Lowercase(std::string value)
        {
            for (char &character : value)
            {
                if (character >= 'A' && character <= 'Z')
                    character = static_cast<char>(character - 'A' + 'a');
            }
            return value;
        }
    }
}
