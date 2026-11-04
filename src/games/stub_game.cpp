#include "games/stub_game.h"

namespace {

class StubGame final : public IGame {
public:
    explicit StubGame(const char *title) : title_(title) {}

    const char *name() const override { return title_; }

    void init() override {}

    void update(float /*dt*/, const ControllerState & /*in*/) override {}

    void draw(DisplayCanvas &g) override {
        g.clear();
        g.setTextSize(1);
        g.setCursor(8, 8);
        g.println(title_);
        g.setCursor(8, 24);
        g.println("COMING SOON");
        g.setCursor(8, 48);
        g.println("SELECT=MENU");
    }

private:
    const char *title_;
};

StubGame gSnake("SNAKE");
StubGame gBreakout("BREAKOUT");

}  // namespace

IGame *createSnakeStub() { return &gSnake; }
IGame *createBreakoutStub() { return &gBreakout; }
