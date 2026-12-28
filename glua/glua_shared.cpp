// glua_shared.cpp
// Shared Lua state for the garrysmod game layer. First slice: state creation,
// print override to the engine console, and the lua_run console command.

#include "glua_shared.h"

extern "C" {
#include "lua.h"
#include "lauxlib.h"
#include "lualib.h"
}

#include "tier0/dbg.h"
#include "tier1/convar.h"

#include <string.h>

static lua_State *s_pLua = NULL;

// Replaces the stock print so Lua output lands on the engine console.
static int GLua_Print( lua_State *L )
{
	int nArgs = lua_gettop( L );
	char buf[2048];
	int len = 0;

	buf[0] = '\0';

	for ( int i = 1; i <= nArgs; ++i )
	{
		const char *pszText = lua_tostring( L, i );
		if ( !pszText )
		{
			pszText = lua_typename( L, lua_type( L, i ) );
		}

		int nTextLen = (int)strlen( pszText );
		if ( len + nTextLen + 2 >= (int)sizeof( buf ) )
			break;

		if ( i > 1 )
		{
			buf[len++] = '\t';
		}

		memcpy( buf + len, pszText, nTextLen );
		len += nTextLen;
		buf[len] = '\0';
	}

	Msg( "%s\n", buf );
	return 0;
}

static void GLua_ReportError( lua_State *L )
{
	const char *pszError = lua_tostring( L, -1 );
	Warning( "GLua error: %s\n", pszError ? pszError : "(non-string error)" );
	lua_pop( L, 1 );
}

bool GLua_Init( void )
{
	if ( s_pLua )
		return true;

	s_pLua = luaL_newstate();
	if ( !s_pLua )
	{
		Warning( "GLua: luaL_newstate failed\n" );
		return false;
	}

	luaL_openlibs( s_pLua );

	lua_pushcclosure( s_pLua, GLua_Print, 0 );
	lua_setglobal( s_pLua, "print" );

	Msg( "GLua initialized (%s)\n", LUA_RELEASE );
	return true;
}

void GLua_Shutdown( void )
{
	if ( !s_pLua )
		return;

	lua_close( s_pLua );
	s_pLua = NULL;
}

bool GLua_IsInitialized( void )
{
	return s_pLua != NULL;
}

lua_State *GLua_GetState( void )
{
	return s_pLua;
}

int GLua_RunString( const char *pszCode, const char *pszChunkName )
{
	if ( !s_pLua || !pszCode )
		return -1;

	if ( luaL_loadbuffer( s_pLua, pszCode, strlen( pszCode ), pszChunkName ? pszChunkName : "=(glua)" ) != 0 )
	{
		GLua_ReportError( s_pLua );
		return -1;
	}

	if ( lua_pcall( s_pLua, 0, 0, 0 ) != 0 )
	{
		GLua_ReportError( s_pLua );
		return -1;
	}

	return 0;
}

// lua_run <code...>: joins the arguments with spaces and runs them.
static void CC_LuaRun( const CCommand &args )
{
	if ( args.ArgC() < 2 )
	{
		Msg( "usage: lua_run <lua code>\n" );
		return;
	}

	char buf[4096];
	int len = 0;
	buf[0] = '\0';

	for ( int i = 1; i < args.ArgC(); ++i )
	{
		const char *pszArg = args[ i ];
		int nArgLen = (int)strlen( pszArg );

		if ( len + nArgLen + 2 >= (int)sizeof( buf ) )
		{
			Warning( "lua_run: code too long\n" );
			return;
		}

		if ( i > 1 )
		{
			buf[len++] = ' ';
		}

		memcpy( buf + len, pszArg, nArgLen );
		len += nArgLen;
		buf[len] = '\0';
	}

	if ( !GLua_IsInitialized() )
	{
		Warning( "lua_run: Lua state is not initialized\n" );
		return;
	}

	GLua_RunString( buf, "lua_run" );
}

static void CC_LuaReset( const CCommand &args )
{
	GLua_Shutdown();
	GLua_Init();
}

static ConCommand lua_run( "lua_run", CC_LuaRun, "Run a line of Lua code.", 0 );
static ConCommand lua_reset( "lua_reset", CC_LuaReset, "Recreate the shared Lua state.", 0 );
