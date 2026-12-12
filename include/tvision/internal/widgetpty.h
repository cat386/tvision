#ifndef TVISION_INTERNAL_WIDGETPTY_H
#define TVISION_INTERNAL_WIDGETPTY_H

#include <memory>
#include <string>
#include <vector>

namespace tvision
{
class WidgetPty
{
public:
    virtual ~WidgetPty() = default;
    static std::unique_ptr<WidgetPty> start(const std::vector<std::string> &, int cols, int rows);
    virtual int readOutput(char *, int capacity) = 0; // -1 when the stream closes.
    virtual bool queueInput(const char *, size_t) = 0;
    virtual void resize(int cols, int rows) = 0;
};
}

#endif
