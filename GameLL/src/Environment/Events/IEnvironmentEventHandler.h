//
// Created by mariakutran on 24.12.2026.
//

#ifndef GAMELL_IENVIRONMENTEVENTHANDLER_H
#define GAMELL_IENVIRONMENTEVENTHANDLER_H


#include "EventTypes.h"

class IEnvironmentEventHandler {
public:

    virtual ~IEnvironmentEventHandler() = default;

    virtual bool OnStart(
        const ActiveEnvironmentEvent& i_event
    ) = 0;

    virtual void OnUpdate(
        const ActiveEnvironmentEvent& i_event,
        float i_deltaTime
    ) = 0;

    virtual void OnFinish(
        const ActiveEnvironmentEvent& i_event
    ) = 0;

    virtual void OnCancel(
        const ActiveEnvironmentEvent& i_event
    ) = 0;
};


#endif //GAMELL_IENVIRONMENTEVENTHANDLER_H
