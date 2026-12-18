/******************************************************************************

          Zero copy protocol parser (string_View)
          "// Splits a delimited packet (e.g., "ISO8583|TXN001|5000|APPROVED") without copying memory
"

*******************************************************************************/

#include <iostream>
#include <vector>
#include <string_view>

using namespace std;
std::vector<std::string_view>Zerocopyprotocolparser(std::string_view payload, char del = '|')
{
    std::vector<std::string_view>fields;
    size_t start = 0;
    //size_t end =sv.size();
    while (start < payload.size())
    {
        size_t end = payload.find(del, start);
        if (end == std::string_view::npos)
        {
            fields.emplace_back(payload.substr(start));

            break;
        }

        else {

            fields.emplace_back(payload.substr(start, end - start));
            start = end + 1;
        }
    }
    return fields;
}

int main()
{
    std::cout << "Hello World" << std::endl;

    std::vector<std::string_view>v;
    std::string_view sv = "ISO8583|TXN001|5000|APPROVED";
    v = Zerocopyprotocolparser(sv);
    for (auto& it : v)
        std::cout << it << " ";
    return 0;
}