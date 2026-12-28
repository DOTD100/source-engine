#ifndef GLUA_SHARED_H
#define GLUA_SHARED_H

#ifdef _WIN32
#define GLUA_EXPORT __declspec(dllexport)
#else
#define GLUA_EXPORT
#endif

struct lua_State;

// Creates the shared Lua state and registers the base bindings.
GLUA_EXPORT bool GLua_Init( void );
// Closes the Lua state.
GLUA_EXPORT void GLua_Shutdown( void );
// True after a successful GLua_Init.
GLUA_EXPORT bool GLua_IsInitialized( void );
// Returns the shared Lua state or NULL when not initialized.
GLUA_EXPORT lua_State *GLua_GetState( void );
// Loads and runs a chunk. Returns 0 on success, -1 on error (error is printed).
GLUA_EXPORT int GLua_RunString( const char *pszCode, const char *pszChunkName );

#endif // GLUA_SHARED_H
