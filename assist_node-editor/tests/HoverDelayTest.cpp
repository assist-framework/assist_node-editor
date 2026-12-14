#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assist/visual/HoverDelay.h>
#include <cassert>

int main() {
    assist::visual::HoverDelay timer;
    assert(!timer.ready(1, 10, 0, 0.0));
    assert(!timer.ready(1, 10, 0, 0.0)); // measurement and draw, same frame
    assert(!timer.ready(1, 10, 1, 0.2));
    assert(timer.ready(1, 10, 2, 0.41));
    assert(!timer.ready(1, 11, 3, 0.42)); // another pin, same owner
    assert(!timer.ready(2, 11, 4, 0.50)); // another component
    assert(timer.ready(2, 11, 5, 0.91));
    assert(!timer.ready(2, 11, 7, 1.5)); // left and reentered
    assert(!timer.ready(0, 0, 8, 2.0));
    assert(!timer.ready(2, 11, 9, 3.0));
    assert(timer.ready(2, 11, 10, 3.41));
    assert(!timer.ready(2, 11, 0, 0.0)); // recreated ImGui context
    assist::visual::HoverDelay otherView;
    assert(!otherView.ready(2, 11, 0, 0.0));
}
