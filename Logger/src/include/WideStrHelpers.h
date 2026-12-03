#ifndef GONDWANA_LOGGER_WIDESTRHELPERS_H
#define GONDWANA_LOGGER_WIDESTRHELPERS_H

#include <string>
#include <string_view>

namespace Gondwana::Logger {

std::wstring StrToWide(std::string_view string);
std::string WideToStr(std::wstring_view wide_string);

}

#endif // GONDWANA_LOGGER_WIDESTRHELPERS_H