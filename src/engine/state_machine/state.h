#ifndef ENGINE_STATE_MACHINE_STATE_H
#define ENGINE_STATE_MACHINE_STATE_H

#include "../data/event.h"
#include "../renderer.h"
#include "../engine.h"
#include "state_machine.h"

class StateMachine;

class State
{
public:
    virtual ~State();

    void initialize();

    virtual void draw(Renderer& renderer) = 0;
    virtual void update(const UpdateState& updateState) = 0;
    virtual void eventProcess(const Event& event) = 0;
    void transiteTo(State* new_state, bool force = false);
    StateMachine* m_state_machine;

    StateMachine* stateMachine() const;

protected:
    State(StateMachine* state_machine);

    virtual void onInitialize();

    void transiteToNull();
    void transiteToNullAndStop();

    bool m_initialized;
};

#endif // STATE_MACHINE_STATE_H