target_sources(taller_common
    PRIVATE
    # .cpp files
    foo.cpp
    networking/liberror.cpp
    networking/resolver.cpp
    networking/resolvererror.cpp
    networking/socket.cpp
    PUBLIC
    # .h files
    foo.h
    networking/liberror.h
    networking/resolver.h
    networking/resolvererror.h
    networking/socket.h
    protocolo/protocol.h
    queue.h
    thread.h
    commands/command.h
    commands/operation.h
    )
