/*
 * Modest IoT Nano-framework (C++ Edition)
 * Author: Angel Velasquez
 * License: CC BY-ND 4.0  (ver lib/ModestIoT/LICENSE)
 *
 * Archivo vendorizado sin modificaciones. No editar: forma parte del framework.
 */
#ifndef MODEST_IOT_EVENT_HANDLER_H
#define MODEST_IOT_EVENT_HANDLER_H

// Un Event representa "algo pasó" (una lectura, un cambio de estado).
struct Event {
    int id;
    explicit Event(int eventId) : id(eventId) {}
    bool operator==(const Event& other) const { return id == other.id; }
};

// Quien sabe reaccionar a un Event implementa esta interfaz.
class EventHandler {
public:
    virtual void on(Event event) = 0;
    virtual ~EventHandler() = default;
};

#endif // MODEST_IOT_EVENT_HANDLER_H
