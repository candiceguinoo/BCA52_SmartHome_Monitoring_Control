
#ifndef ROOM_CONFIG_H
#define ROOM_CONFIG_H

/* Available room identifiers */
typedef enum {
    ROOM_KITCHEN = 1,
    ROOM_BATHROOM,
    ROOM_BEDROOM,
    ROOM_LIVING_ROOM
} room_id_t;

/* Default configuration.
   These values will be overridden for each board later. */
#ifndef ROOM_ID
#define ROOM_ID ROOM_KITCHEN
#endif

#ifndef DEVICE_ID
#define DEVICE_ID "esp32-node"
#endif

#endif /* ROOM_CONFIG_H */
