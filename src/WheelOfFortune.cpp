// Wheel of Fortune — FFGL source plugin (macOS / Windows rebuild of VJOstrovWheelOfFortune.dll)
// Mode "Wheel": behaviour, palettes, geometry and shader of the original plugin.
// Mode "Randomizer": a card with rotating rays where names (and photos) shuffle, slow down and land on the winner.
// Photos: pick any image in a folder -> all jpg/png in that folder are used (as participants, or matched to names).

#ifdef FFGL16
// Resolume 6: FFGL 1.6 SDK, legacy OpenGL 2.1 context
#include <FFGL.h>
#include <FFGLLib.h>
#include <FFGLPluginSDK.h>
#ifndef GL_GENERATE_MIPMAP
#define GL_GENERATE_MIPMAP 0x8191
#endif
typedef CFreeFrameGLPlugin PluginBase;
#else
// Resolume 7: FFGL 2.x SDK, OpenGL 4.1 core context
#include <FFGLSDK.h>
typedef CFFGLPlugin PluginBase;
#endif
#ifndef _WIN32
#ifndef FFGL16
#include <OpenGL/gl3.h>
#endif
#include <dirent.h>
#endif
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <memory>
#include <mutex>
#include <condition_variable>
#include <deque>
#include <set>
#include <thread>
#include <atomic>
#include <random>
#include <string>
#include <vector>
#include <array>

#ifdef _WIN32
#ifndef CP_UTF8
#define CP_UTF8 65001
extern "C" __declspec( dllimport ) int __stdcall MultiByteToWideChar( unsigned int, unsigned long, const char*, int, wchar_t*, int );
extern "C" __declspec( dllimport ) int __stdcall WideCharToMultiByte( unsigned int, unsigned long, const wchar_t*, int, char*, int, const char*, int* );
#endif
static std::wstring toWide( const std::string& s )
{
	int n = MultiByteToWideChar( CP_UTF8, 0, s.c_str(), -1, nullptr, 0 );
	if( n <= 0 ) return L"";
	std::wstring w( n, L'\0' );
	MultiByteToWideChar( CP_UTF8, 0, s.c_str(), -1, &w[ 0 ], n );
	w.resize( n - 1 );
	return w;
}
static std::string fromWide( const wchar_t* w )
{
	int n = WideCharToMultiByte( CP_UTF8, 0, w, -1, nullptr, 0, nullptr, nullptr );
	if( n <= 0 ) return "";
	std::string s( n, '\0' );
	WideCharToMultiByte( CP_UTF8, 0, w, -1, &s[ 0 ], n, nullptr, nullptr );
	s.resize( n - 1 );
	return s;
}
#endif

// read a whole file given a UTF-8 path
static bool readFileUtf8Path( const std::string& path, std::string& out )
{
#ifdef _WIN32
	FILE* f = _wfopen( toWide( path ).c_str(), L"rb" );
#else
	FILE* f = fopen( path.c_str(), "rb" );
#endif
	if( !f ) return false;
	out.clear();
	char buf[ 65536 ];
	size_t r;
	while( ( r = fread( buf, 1, sizeof buf, f ) ) > 0 ) out.append( buf, r );
	fclose( f );
	return true;
}

// list file names (not paths) in a directory, UTF-8
static std::vector< std::string > listDir( const std::string& dir )
{
	std::vector< std::string > out;
#ifdef _WIN32
	WIN32_FIND_DATAW fd;
	std::wstring pat = toWide( dir + "\\*" );
	HANDLE h = FindFirstFileW( pat.c_str(), &fd );
	if( h == INVALID_HANDLE_VALUE ) return out;
	do
	{
		if( !( fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY ) ) out.push_back( fromWide( fd.cFileName ) );
	} while( FindNextFileW( h, &fd ) );
	FindClose( h );
#else
	DIR* d = opendir( dir.c_str() );
	if( !d ) return out;
	while( dirent* e = readdir( d ) )
	{
		if( e->d_name[ 0 ] == '.' ) continue;
		out.push_back( e->d_name );
	}
	closedir( d );
#endif
	return out;
}

static std::string dirName( const std::string& p )
{
	size_t k = p.find_last_of( "/\\" );
	return k == std::string::npos ? std::string( "." ) : p.substr( 0, k );
}

#include <sys/stat.h>
#ifdef _WIN32
extern "C" __declspec( dllimport ) long __stdcall SHGetFolderPathW( void*, int, void*, unsigned long, wchar_t* );
#endif
// modification time of a file (or -1 if it does not exist)
static long long fileMTime( const std::string& path )
{
#ifdef _WIN32
	struct _stat64 st;
	if( _wstat64( toWide( path ).c_str(), &st ) != 0 ) return -1;
	return (long long)st.st_mtime;
#else
	struct stat st;
	if( stat( path.c_str(), &st ) != 0 ) return -1;
	return (long long)st.st_mtime;
#endif
}
static void makeDir( const std::string& path )
{
#ifdef _WIN32
	CreateDirectoryW( toWide( path ).c_str(), nullptr );
#else
	mkdir( path.c_str(), 0755 );
#endif
}
static bool writeFileUtf8Path( const std::string& path, const std::string& data )
{
#ifdef _WIN32
	FILE* f = _wfopen( toWide( path ).c_str(), L"wb" );
#else
	FILE* f = fopen( path.c_str(), "wb" );
#endif
	if( !f ) return false;
	fwrite( data.data(), 1, data.size(), f );
	fclose( f );
	return true;
}
// Documents/LuckySpin
static std::string luckyDir()
{
#ifdef _WIN32
	wchar_t buf[ 1024 ] = { 0 };
	std::string docs;
	if( SHGetFolderPathW( nullptr, 5 /*CSIDL_PERSONAL*/, nullptr, 0, buf ) == 0 ) docs = fromWide( buf );
	else if( const char* u = getenv( "USERPROFILE" ) ) docs = std::string( u ) + "\\Documents";
	return docs.empty() ? std::string() : docs + "\\LuckySpin";
#else
	const char* h = getenv( "HOME" );
	return h ? std::string( h ) + "/Documents/LuckySpin" : std::string();
#endif
}
#ifdef _WIN32
static const char PATH_SEP = '\\';
#else
static const char PATH_SEP = '/';
#endif

#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#include "stb_truetype.h"
#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_STATIC
#define STBI_ONLY_JPEG
#define STBI_ONLY_PNG
#define STBI_NO_STDIO
#include "stb_image.h"
#include "emoji_data.h"
#include "sound.h"

// ---------------------------------------------------------------------------------------------
// Plugin info
// ---------------------------------------------------------------------------------------------
class WheelOfFortune;
#ifdef FFGL16
static FFResult __stdcall CreateWheelOfFortune( CFreeFrameGLPlugin** pp );
static CFFGLPluginInfo PluginInfo( CreateWheelOfFortune, "VJWF", "Wheel of Fortune",
                                   1, 0, 2, 0, FF_SOURCE, "Random participant wheel / randomizer", "LuckySpin" );
#else
static CFFGLPluginInfo PluginInfo( PluginFactory< WheelOfFortune >, "VJWF", "Wheel of Fortune",
                                   2, 1, 2, 0, FF_SOURCE, "Random participant wheel / randomizer", "LuckySpin" );
#endif

// ---------------------------------------------------------------------------------------------
// Shaders. mode 0 = the original wheel shader; mode 1 = randomizer card with rays.
// ---------------------------------------------------------------------------------------------
#ifdef FFGL16
static const char* kVS = R"(#version 120
attribute vec4 vPosition;attribute vec2 vUV;varying vec2 uv;void main(){gl_Position=vec4(vPosition.x,-vPosition.y,vPosition.zw);uv=vUV;}
)";
static const char* kFS = R"(#version 120
varying vec2 uv;
#define texture texture2D
#define fragColor gl_FragColor
uniform sampler2D wheelTex,overlayTex,cardTex,listTex,emoTex;
)"
#else
static const char* kVS = R"(#version 410 core
layout(location=0) in vec4 vPosition;layout(location=1) in vec2 vUV;out vec2 uv;void main(){gl_Position=vPosition;uv=vUV;}
)";
static const char* kFS = R"(#version 410 core
in vec2 uv;out vec4 fragColor;
uniform sampler2D wheelTex,overlayTex,cardTex,listTex,emoTex;
)"
#endif
R"(
uniform vec2 aspect,pos;
uniform float scale,angle,bg,celebrate,elapsed;
uniform int mode;
uniform float cardSize,time,pulse,listAlpha;
uniform int sprN;
uniform vec4 sprA[8];
uniform vec4 sprB[8];
uniform vec4 sprC[8];
vec4 sprites(vec2 p,vec4 r,float layer,float fade){
 for(int i=0;i<8;i++){
  if(i>=sprN)break;
  if(abs(sprB[i].w-layer)>.5)continue;
  vec2 d=(p-sprA[i].xy)/sprA[i].z;
  float ca=cos(sprC[i].x),sa=sin(sprC[i].x);
  vec2 l=vec2(ca*d.x+sa*d.y,-sa*d.x+ca*d.y)+.5;
  if(all(greaterThanEqual(l,vec2(0)))&&all(lessThanEqual(l,vec2(1)))){
   if(sprB[i].z>.5)l.x=1.-l.x;
   vec2 uvs=sprB[i].xy+clamp(l,vec2(.004),vec2(.996))*sprC[i].zw;
   vec4 c=texture(emoTex,uvs);
   float band=1.-smoothstep(0.,.09,abs(l.x+l.y*.6-sprC[i].y));
   c.rgb+=band*.55*c.a;
   c*=sprA[i].w*fade;
   r=c+r*(1.-c.a);
  }
 }
 return r;
}
uniform vec3 rayA,rayB;
void main(){
 vec2 p=(vec2(uv.x,1.-uv.y)-pos)*aspect/scale;
 vec4 r=vec4(0);
 if(mode==0){
  float c=cos(angle),s=sin(angle);vec2 q=mat2(c,-s,s,c)*p+.5;vec4 w=vec4(0);
  if(all(greaterThanEqual(q,vec2(0)))&&all(lessThanEqual(q,vec2(1))))w=texture(wheelTex,q);
  q=p+.5;vec4 o=vec4(0);
  if(all(greaterThanEqual(q,vec2(0)))&&all(lessThanEqual(q,vec2(1))))o=texture(overlayTex,q);
  r=o+w*(1.-o.a);
 }else{
  vec2 cc=p/cardSize;
  float rr=.07;vec2 d=abs(cc)-vec2(.5-rr);
  float sd=length(max(d,0.))+min(max(d.x,d.y),0.)-rr;
  float aa=max(fwidth(sd),1e-5);
  float inside=clamp(.5-sd/aa,0.,1.);
  if(inside>0.){
   float a=atan(cc.y,cc.x)+time*.12;
   float v=sin(a*14.);float wv=max(fwidth(v),1e-4);
   vec3 col=mix(rayA,rayB,smoothstep(-wv,wv,v));
   col*=1.+.12*(1.-clamp(length(cc)*1.6,0.,1.));
   vec4 bgc=vec4(col,1.)*inside;
   vec2 q=cc/(1.+pulse)+.5;vec4 o=vec4(0);
   if(all(greaterThanEqual(q,vec2(0)))&&all(lessThanEqual(q,vec2(1))))o=texture(cardTex,q)*inside;
   r=o+bgc*(1.-o.a);
  }
 }
 r=sprites(p,r,0.,1.);
 r*=1.-listAlpha;
 if(listAlpha>0.){vec2 lq=p/cardSize+.5;if(all(greaterThanEqual(lq,vec2(0)))&&all(lessThanEqual(lq,vec2(1)))){vec4 l=texture(listTex,lq)*listAlpha;r=l+r*(1.-l.a);}
  r=sprites(p,r,1.,listAlpha);}
 if(celebrate>0.5&&elapsed<4.){for(int i=0;i<48;i++){float f=float(i);vec2 k=vec2(fract(sin(f*12.9898+2.)*43758.5453),fract(sin(f*78.233+1.)*12345.67));vec2 d=uv-vec2(k.x+.02*sin(elapsed*3.+f),1.2-k.y*.7-elapsed*(.18+k.x*.2));if(abs(d.x)<.003&&abs(d.y)<.008){r=vec4(.5+.5*cos(f+vec3(0,2,4)),1);}}}
 r.a+=bg*(1.-r.a);fragColor=r;
}
)";

// ---------------------------------------------------------------------------------------------
// Constants
// ---------------------------------------------------------------------------------------------
static const int TEX  = 1536;// wheel / overlay textures (as the original)
static const int CARD = 1024;// randomizer card texture
static const int ATLAS_W = 3072, ATLAS_H = 2304;// 4 x 3 emoji sheets of 768 px (6 x 6 cells of 128 px)
static const uint32_t PALETTES[ 4 ][ 8 ] = {
	{ 0xbc4855, 0x237f91, 0xca9340, 0x4e6fa9, 0xa34c79, 0x498b73, 0xba6741, 0x625d9b },// Classic
	{ 0x242424, 0x9b762e, 0x393939, 0xbd984a, 0x161616, 0x856327, 0x414141, 0xd2ad62 },// Luxury
	{ 0x232323, 0x777777, 0x333333, 0x999999, 0x444444, 0x666666, 0x292929, 0xaaaaaa },// Mono
	{ 0xe94560, 0x00a8cc, 0x8a48dc, 0x19a974, 0xf18f01, 0x3f51b5, 0xd94aa5, 0x008f95 },// Bright
};
// randomizer ray colours per palette (two alternating rays)
static const uint32_t RAYS[ 4 ][ 2 ] = {
	{ 0x4f9ff8, 0x63b7f8 },// Classic: blue, like the reference
	{ 0x1b1b1f, 0x2a2620 },// Luxury: black / dark gold
	{ 0x3a3a3a, 0x4a4a4a },// Mono
	{ 0x7b3fe4, 0xe94588 },// Bright
};
static const uint32_t GOLD = 0xffe0b769;
static const uint32_t DARK = 0xff18191f;

enum
{
	// 1. list
	P_PARTICIPANTS = 0,
	P_TXTPATH,
	P_PHOTOS,
	P_SOURCE,
	// 2. control
	P_SPINWHEEL,
	P_RANDOMIZE,
	P_RESET,
	P_SHOWLIST,
	// 3. options
	P_REMOVEWINNER,
	P_SHOWWINNER,
	P_WINNERPOS,
	P_CONFETTI,
	P_EMOJI,
	P_SOUND,
	P_VOLUME,
	P_DURATION,
	P_TURNS,
	// 4. look
	P_WHEELSIZE,
	P_POSX,
	P_POSY,
	P_FONTSIZE,
	P_PALETTE,
	P_HUE,
	P_BORDER,
	P_BACKGROUND,
	// 5. language
	P_LANGUAGE,
	P_COUNT
};

// ---------------------------------------------------------------------------------------------
// UTF-8 helpers
// ---------------------------------------------------------------------------------------------
typedef std::vector< uint32_t > U32;
static U32 utf8Decode( const std::string& s )
{
	U32 out;
	size_t i = 0, n = s.size();
	while( i < n )
	{
		unsigned char c = (unsigned char)s[ i ];
		uint32_t cp;
		int len;
		if( c < 0x80 ) { cp = c; len = 1; }
		else if( ( c >> 5 ) == 6 ) { cp = c & 0x1f; len = 2; }
		else if( ( c >> 4 ) == 14 ) { cp = c & 0x0f; len = 3; }
		else if( ( c >> 3 ) == 30 ) { cp = c & 0x07; len = 4; }
		else { out.push_back( 0xFFFD ); i++; continue; }
		if( i + len > n ) { out.push_back( 0xFFFD ); break; }
		bool ok = true;
		for( int k = 1; k < len; k++ )
		{
			unsigned char cc = (unsigned char)s[ i + k ];
			if( ( cc >> 6 ) != 2 ) { ok = false; break; }
			cp = ( cp << 6 ) | ( cc & 0x3f );
		}
		if( !ok ) { out.push_back( 0xFFFD ); i++; continue; }
		out.push_back( cp );
		i += len;
	}
	return out;
}
static uint32_t lowerCp( uint32_t c )
{
	if( c >= 'A' && c <= 'Z' ) return c + 32;
	if( c >= 0x410 && c <= 0x42F ) return c + 0x20;
	if( c >= 0x400 && c <= 0x40F ) return c + 0x50;
	if( c == 0x490 ) return 0x491;
	if( c == 0x2019 || c == 0x02BC ) return '\'';
	return c;
}
static U32 keyOf( const U32& s )
{
	U32 k;
	for( uint32_t c : s )
		if( c != ' ' && c != '_' && c != '-' && c != '.' ) k.push_back( lowerCp( c ) );
	return k;
}

// ---------------------------------------------------------------------------------------------
// Font (Arial Bold, with fallbacks)
// ---------------------------------------------------------------------------------------------
struct Font
{
	std::vector< unsigned char > data;
	stbtt_fontinfo info{};
	bool ok = false;
	float ascentEm = 0.905f, descentEm = 0.212f;

	static Font& get()
	{
		static Font f;
		static std::once_flag once;
		std::call_once( once, [] { f.load(); } );
		return f;
	}

	void load()
	{
		std::vector< std::string > paths;
#ifdef _WIN32
		std::string win = "C:\\Windows";
		if( const char* e = getenv( "WINDIR" ) ) win = e;
		paths = { win + "\\Fonts\\arialbd.ttf", win + "\\Fonts\\arial.ttf", win + "\\Fonts\\segoeuib.ttf" };
#else
		paths = { "/System/Library/Fonts/Supplemental/Arial Bold.ttf", "/Library/Fonts/Arial Bold.ttf",
		          "/System/Library/Fonts/Supplemental/Arial.ttf", "/Library/Fonts/Arial.ttf",
		          "/System/Library/Fonts/Helvetica.ttc", "/System/Library/Fonts/HelveticaNeue.ttc" };
#ifdef WOF_TEST
		paths.push_back( "/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf" );
#endif
#endif
		for( const auto& p : paths )
		{
			std::string raw;
			if( !readFileUtf8Path( p, raw ) || raw.size() < 64 ) continue;
			data.assign( raw.begin(), raw.end() );
			int off = stbtt_GetFontOffsetForIndex( data.data(), 0 );
			if( off < 0 || !stbtt_InitFont( &info, data.data(), off ) ) { data.clear(); continue; }
			ok      = true;
			int upem = ttUSHORT( data.data() + info.head + 18 );
			stbtt_uint32 os2 = stbtt__find_table( data.data(), (stbtt_uint32)off, "OS/2" );
			if( os2 && upem > 0 )
			{
				ascentEm  = ttUSHORT( data.data() + os2 + 74 ) / (float)upem;
				descentEm = ttUSHORT( data.data() + os2 + 76 ) / (float)upem;
			}
			return;
		}
	}
	float advance( uint32_t cp, float scale ) const
	{
		int adv, lsb;
		stbtt_GetCodepointHMetrics( &info, (int)cp, &adv, &lsb );
		return adv * scale;
	}
	float width( const U32& t, float px ) const
	{
		if( !ok ) return 0;
		float sc = stbtt_ScaleForMappingEmToPixels( &info, px ), w = 0;
		for( uint32_t c : t ) w += advance( c, sc );
		return w;
	}
};

// ---------------------------------------------------------------------------------------------
// Images (photos): straight-alpha ARGB, downscaled to <= 640 px, EXIF orientation applied
// ---------------------------------------------------------------------------------------------
struct Image
{
	int w = 0, h = 0;
	std::vector< uint32_t > px;
};

static int exifOrientation( const unsigned char* d, size_t n )
{
	if( n < 4 || d[ 0 ] != 0xFF || d[ 1 ] != 0xD8 ) return 1;
	size_t i = 2;
	while( i + 4 < n )
	{
		if( d[ i ] != 0xFF ) return 1;
		unsigned m = d[ i + 1 ];
		size_t len = ( d[ i + 2 ] << 8 ) | d[ i + 3 ];
		if( m == 0xE1 && i + 4 + len <= n + 2 && len > 14 && !memcmp( d + i + 4, "Exif\0\0", 6 ) )
		{
			const unsigned char* t = d + i + 10;
			size_t tl = len - 8;
			bool le = t[ 0 ] == 'I';
			auto u16 = [&]( size_t o ) -> unsigned { return o + 2 > tl ? 0 : ( le ? t[ o ] | ( t[ o + 1 ] << 8 ) : ( t[ o ] << 8 ) | t[ o + 1 ] ); };
			auto u32 = [&]( size_t o ) -> size_t { return o + 4 > tl ? 0 : ( le ? ( t[ o ] | ( t[ o + 1 ] << 8 ) | ( t[ o + 2 ] << 16 ) | ( (size_t)t[ o + 3 ] << 24 ) )
				                                                               : ( ( (size_t)t[ o ] << 24 ) | ( t[ o + 1 ] << 16 ) | ( t[ o + 2 ] << 8 ) | t[ o + 3 ] ) ); };
			size_t ifd = u32( 4 );
			unsigned cnt = u16( ifd );
			for( unsigned k = 0; k < cnt; k++ )
			{
				size_t e = ifd + 2 + k * 12;
				if( u16( e ) == 0x0112 ) { unsigned v = u16( e + 8 ); return ( v >= 1 && v <= 8 ) ? (int)v : 1; }
			}
			return 1;
		}
		if( m == 0xDA ) return 1;
		i += 2 + len;
	}
	return 1;
}

static std::shared_ptr< Image > loadImage( const std::string& path, int MAXD = 640 )
{
	std::string raw;
	if( !readFileUtf8Path( path, raw ) ) return nullptr;
	int w, h, ch;
	unsigned char* p = stbi_load_from_memory( (const unsigned char*)raw.data(), (int)raw.size(), &w, &h, &ch, 4 );
	if( !p ) return nullptr;
	int orient = exifOrientation( (const unsigned char*)raw.data(), raw.size() );
	// box downscale
	int f = 1;
	while( std::max( w, h ) / f > MAXD ) f++;
	int sw = w / f, sh = h / f;
	std::vector< uint32_t > small( (size_t)sw * sh );
	for( int y = 0; y < sh; y++ )
		for( int x = 0; x < sw; x++ )
		{
			unsigned r = 0, g = 0, b = 0, a = 0;
			for( int yy = 0; yy < f; yy++ )
				for( int xx = 0; xx < f; xx++ )
				{
					const unsigned char* s = p + ( ( (size_t)( y * f + yy ) * w ) + ( x * f + xx ) ) * 4;
					r += s[ 0 ]; g += s[ 1 ]; b += s[ 2 ]; a += s[ 3 ];
				}
			unsigned q = f * f;
			small[ (size_t)y * sw + x ] = ( ( a / q ) << 24 ) | ( ( r / q ) << 16 ) | ( ( g / q ) << 8 ) | ( b / q );
		}
	stbi_image_free( p );
	// apply orientation
	auto img  = std::make_shared< Image >();
	bool swap = orient >= 5;
	img->w = swap ? sh : sw;
	img->h = swap ? sw : sh;
	img->px.resize( (size_t)img->w * img->h );
	for( int y = 0; y < img->h; y++ )
		for( int x = 0; x < img->w; x++ )
		{
			int sx, sy;
			switch( orient )
			{
			case 2: sx = sw - 1 - x; sy = y; break;
			case 3: sx = sw - 1 - x; sy = sh - 1 - y; break;
			case 4: sx = x; sy = sh - 1 - y; break;
			case 5: sx = y; sy = x; break;
			case 6: sx = y; sy = sh - 1 - x; break;
			case 7: sx = sw - 1 - y; sy = sh - 1 - x; break;
			case 8: sx = sw - 1 - y; sy = x; break;
			default: sx = x; sy = y; break;
			}
			img->px[ (size_t)y * img->w + x ] = small[ (size_t)sy * sw + sx ];
		}
	return img;
}

static bool isImageName( const std::string& n )
{
	size_t k = n.find_last_of( '.' );
	if( k == std::string::npos ) return false;
	std::string e = n.substr( k + 1 );
	for( auto& c : e ) c = (char)tolower( (unsigned char)c );
	return e == "jpg" || e == "jpeg" || e == "png";
}

// ---------------------------------------------------------------------------------------------
// Canvas: premultiplied 0xAARRGGBB, anti-aliased primitives
// ---------------------------------------------------------------------------------------------
struct Canvas
{
	int W, H;
	std::vector< uint32_t > px;
	explicit Canvas( int s ) : W( s ), H( s ), px( (size_t)s * s, 0 ) {}
	void clear() { std::fill( px.begin(), px.end(), 0u ); }

	inline void blend( int x, int y, uint32_t argb, float cov )
	{
		if( cov <= 0.f ) return;
		if( cov > 1.f ) cov = 1.f;
		float sa = ( ( argb >> 24 ) & 255 ) / 255.f * cov;
		if( sa <= 0.f ) return;
		float sr = ( ( argb >> 16 ) & 255 ) * sa, sg = ( ( argb >> 8 ) & 255 ) * sa, sb = ( argb & 255 ) * sa;
		uint32_t& d = px[ (size_t)y * W + x ];
		float inv   = 1.f - sa;
		float da = ( ( d >> 24 ) & 255 ) * inv + 255.f * sa;
		float dr = ( ( d >> 16 ) & 255 ) * inv + sr;
		float dg = ( ( d >> 8 ) & 255 ) * inv + sg;
		float db = ( d & 255 ) * inv + sb;
		auto q   = []( float v ) { return (uint32_t)std::min( 255.f, std::max( 0.f, v + 0.5f ) ); };
		d        = ( q( da ) << 24 ) | ( q( dr ) << 16 ) | ( q( dg ) << 8 ) | q( db );
	}
	static inline float clamp01( float v ) { return v < 0 ? 0 : ( v > 1 ? 1 : v ); }

	template< class F >
	void scan( float x0, float y0, float x1, float y1, F cov, uint32_t color )
	{
		int ix0 = std::max( 0, (int)std::floor( x0 ) - 1 ), iy0 = std::max( 0, (int)std::floor( y0 ) - 1 );
		int ix1 = std::min( W - 1, (int)std::ceil( x1 ) + 1 ), iy1 = std::min( H - 1, (int)std::ceil( y1 ) + 1 );
		for( int y = iy0; y <= iy1; y++ )
			for( int x = ix0; x <= ix1; x++ )
			{
				float c = cov( x + 0.5f, y + 0.5f );
				if( c > 0.f ) blend( x, y, color, c );
			}
	}

	void fillCircle( float x, float y, float d, uint32_t color )
	{
		float r = d * 0.5f, cx = x + r, cy = y + r;
		scan( x, y, x + d, y + d, [&]( float a, float b ) {
			return clamp01( r - std::sqrt( ( a - cx ) * ( a - cx ) + ( b - cy ) * ( b - cy ) ) + 0.5f );
		}, color );
	}
	void fillRing( float cx, float cy, float ro, float ri, uint32_t color )
	{
		scan( cx - ro, cy - ro, cx + ro, cy + ro, [&]( float a, float b ) {
			float d = std::sqrt( ( a - cx ) * ( a - cx ) + ( b - cy ) * ( b - cy ) );
			return clamp01( ro - d + 0.5f ) * clamp01( d - ri + 0.5f );
		}, color );
	}
	// ellipse; half: 0 full, 1 lower half only
	void fillEllipse( float cx, float cy, float rx, float ry, uint32_t color, int half = 0 )
	{
		float m = std::min( rx, ry );
		scan( cx - rx, cy - ry, cx + rx, cy + ry, [&]( float a, float b ) {
			float nx = ( a - cx ) / rx, ny = ( b - cy ) / ry;
			float c  = clamp01( ( 1.f - std::sqrt( nx * nx + ny * ny ) ) * m + 0.5f );
			if( half == 1 ) c *= clamp01( b - cy + 0.5f );
			return c;
		}, color );
	}
	// every sector of a wheel in one pass over the disc (big lists: 500 thin wedges drawn one by one
	// would each scan a large bounding box); the edge between neighbours is antialiased
	template< class F >
	void fillSectors( float cx, float cy, float r, int n, float startDeg, F colorOf )
	{
		const int x0 = std::max( 0, (int)std::floor( cx - r - 1 ) ), x1 = std::min( W - 1, (int)std::ceil( cx + r + 1 ) );
		const int y0 = std::max( 0, (int)std::floor( cy - r - 1 ) ), y1 = std::min( H - 1, (int)std::ceil( cy + r + 1 ) );
		const double step = 2 * M_PI / n, a0 = startDeg * M_PI / 180.0;
		auto mix = []( uint32_t a, uint32_t b, float t ) {
			uint32_t o = 0;
			for( int sh = 0; sh <= 24; sh += 8 )
			{
				float va = ( ( a >> sh ) & 255 ), vb = ( ( b >> sh ) & 255 );
				o |= (uint32_t)( va + ( vb - va ) * t + 0.5f ) << sh;
			}
			return o;
		};
		for( int y = y0; y <= y1; y++ )
			for( int x = x0; x <= x1; x++ )
			{
				float dx = x + 0.5f - cx, dy = y + 0.5f - cy;
				float d = std::sqrt( dx * dx + dy * dy );
				float c = clamp01( r - d + 0.5f );
				if( c <= 0 ) continue;
				double a = std::atan2( (double)dy, (double)dx ) - a0;
				a = std::fmod( a, 2 * M_PI );
				if( a < 0 ) a += 2 * M_PI;
				double f = a / step;
				int i    = std::min( n - 1, (int)f );
				double fr = f - i;
				uint32_t col = colorOf( i );
				double edge = std::min( fr, 1.0 - fr ) * step * d;// distance to the nearer edge, in pixels
				if( edge < 0.5 && d > 1.f )
				{
					int j = fr < 0.5 ? ( i + n - 1 ) % n : ( i + 1 ) % n;
					col   = mix( col, colorOf( j ), (float)( 0.5 - edge ) );
				}
				blend( x, y, col, c );
			}
	}
	void fillPie( float x, float y, float d, float startDeg, float sweepDeg, uint32_t color )
	{
		float r = d * 0.5f, cx = x + r, cy = y + r;
		double a0 = startDeg * M_PI / 180.0, a1 = ( startDeg + sweepDeg ) * M_PI / 180.0;
		bool full = sweepDeg >= 359.999f;
		float n0x = (float)-std::sin( a0 ), n0y = (float)std::cos( a0 );
		float n1x = (float)std::sin( a1 ), n1y = (float)-std::cos( a1 );
		bool big  = sweepDeg > 180.f;
		float bx0 = cx, by0 = cy, bx1 = cx, by1 = cy;
		auto addPt = [&]( double a ) {
			float px_ = cx + r * (float)std::cos( a ), py_ = cy + r * (float)std::sin( a );
			bx0 = std::min( bx0, px_ ); bx1 = std::max( bx1, px_ ); by0 = std::min( by0, py_ ); by1 = std::max( by1, py_ );
		};
		if( full ) { bx0 = x; by0 = y; bx1 = x + d; by1 = y + d; }
		else
		{
			addPt( a0 ); addPt( a1 );
			for( int k = -8; k <= 8; k++ )
			{
				double a = k * M_PI / 2;
				if( a > a0 && a < a1 ) addPt( a );
			}
		}
		scan( bx0, by0, bx1, by1, [&]( float px_, float py_ ) {
			float dx = px_ - cx, dy = py_ - cy;
			float c  = clamp01( r - std::sqrt( dx * dx + dy * dy ) + 0.5f );
			if( c <= 0 || full ) return c;
			float h0 = clamp01( dx * n0x + dy * n0y + 0.5f );
			float h1 = clamp01( dx * n1x + dy * n1y + 0.5f );
			return c * ( big ? std::max( h0, h1 ) : std::min( h0, h1 ) );
		}, color );
	}
	void drawLine( float x0, float y0, float x1, float y1, float width, uint32_t color )
	{
		float dx = x1 - x0, dy = y1 - y0, len = std::sqrt( dx * dx + dy * dy );
		if( len < 1e-4f ) return;
		float ux = dx / len, uy = dy / len, hw = width * 0.5f;
		scan( std::min( x0, x1 ) - hw, std::min( y0, y1 ) - hw, std::max( x0, x1 ) + hw, std::max( y0, y1 ) + hw,
		      [&]( float px_, float py_ ) {
			      float rx = px_ - x0, ry = py_ - y0;
			      float t = rx * ux + ry * uy, s = std::fabs( -rx * uy + ry * ux );
			      float cw = hw < 0.5f ? clamp01( 1.f - s ) * width : clamp01( hw - s + 0.5f );
			      return cw * clamp01( t + 0.5f ) * clamp01( len - t + 0.5f );
		      }, color );
	}
	// rectangle with optional corner radius
	void fillRect( float x, float y, float w, float h, uint32_t color, float rad = 0.f )
	{
		rad = std::min( rad, std::min( w, h ) * 0.5f );
		scan( x, y, x + w, y + h, [&]( float a, float b ) {
			if( rad <= 0.f )
				return clamp01( std::min( a - x, x + w - a ) + 0.5f ) * clamp01( std::min( b - y, y + h - b ) + 0.5f );
			float qx = std::fabs( a - ( x + w * 0.5f ) ) - ( w * 0.5f - rad ), qy = std::fabs( b - ( y + h * 0.5f ) ) - ( h * 0.5f - rad );
			float ox = std::max( qx, 0.f ), oy = std::max( qy, 0.f );
			float sd = std::sqrt( ox * ox + oy * oy ) + std::min( std::max( qx, qy ), 0.f ) - rad;
			return clamp01( 0.5f - sd );
		}, color );
	}
	void fillTriangle( const float* p, uint32_t color )
	{
		float area = ( p[ 2 ] - p[ 0 ] ) * ( p[ 5 ] - p[ 1 ] ) - ( p[ 3 ] - p[ 1 ] ) * ( p[ 4 ] - p[ 0 ] );
		float sgn  = area >= 0 ? 1.f : -1.f;
		float nx[ 3 ], ny[ 3 ], c[ 3 ];
		for( int i = 0; i < 3; i++ )
		{
			float ax = p[ i * 2 ], ay = p[ i * 2 + 1 ], bx = p[ ( ( i + 1 ) % 3 ) * 2 ], by = p[ ( ( i + 1 ) % 3 ) * 2 + 1 ];
			float ex = bx - ax, ey = by - ay, l = std::sqrt( ex * ex + ey * ey );
			nx[ i ] = -ey / l * sgn; ny[ i ] = ex / l * sgn;
			c[ i ]  = -( nx[ i ] * ax + ny[ i ] * ay );
		}
		float x0 = std::min( { p[ 0 ], p[ 2 ], p[ 4 ] } ), x1 = std::max( { p[ 0 ], p[ 2 ], p[ 4 ] } );
		float y0 = std::min( { p[ 1 ], p[ 3 ], p[ 5 ] } ), y1 = std::max( { p[ 1 ], p[ 3 ], p[ 5 ] } );
		scan( x0, y0, x1, y1, [&]( float a, float b ) {
			float m = 1.f;
			for( int i = 0; i < 3; i++ ) m = std::min( m, clamp01( nx[ i ] * a + ny[ i ] * b + c[ i ] + 0.5f ) );
			return m;
		}, color );
	}

	// photo cropped into a circle (cover fit)
	void drawPhotoCircle( const Image& img, float cx, float cy, float d )
	{
		float r = d * 0.5f, sc = d / (float)std::min( img.w, img.h );
		auto at = [&]( int x, int y ) {
			x = std::clamp( x, 0, img.w - 1 ); y = std::clamp( y, 0, img.h - 1 );
			return img.px[ (size_t)y * img.w + x ];
		};
		int ix0 = std::max( 0, (int)( cx - r ) - 1 ), iy0 = std::max( 0, (int)( cy - r ) - 1 );
		int ix1 = std::min( W - 1, (int)( cx + r ) + 1 ), iy1 = std::min( H - 1, (int)( cy + r ) + 1 );
		for( int y = iy0; y <= iy1; y++ )
			for( int x = ix0; x <= ix1; x++ )
			{
				float a = x + 0.5f - cx, b = y + 0.5f - cy;
				float cov = clamp01( r - std::sqrt( a * a + b * b ) + 0.5f );
				if( cov <= 0 ) continue;
				float u = a / sc + img.w * 0.5f - 0.5f, v = b / sc + img.h * 0.5f - 0.5f;
				int iu = (int)std::floor( u ), iv = (int)std::floor( v );
				float fu = u - iu, fv = v - iv;
				uint32_t p00 = at( iu, iv ), p10 = at( iu + 1, iv ), p01 = at( iu, iv + 1 ), p11 = at( iu + 1, iv + 1 );
				uint32_t outc = 0;
				for( int sh = 0; sh < 32; sh += 8 )
				{
					float v0 = ( ( p00 >> sh ) & 255 ) * ( 1 - fu ) + ( ( p10 >> sh ) & 255 ) * fu;
					float v1 = ( ( p01 >> sh ) & 255 ) * ( 1 - fu ) + ( ( p11 >> sh ) & 255 ) * fu;
					outc |= (uint32_t)std::clamp( v0 * ( 1 - fv ) + v1 * fv + 0.5f, 0.f, 255.f ) << sh;
				}
				blend( x, y, outc, cov );
			}
	}

	// GDI+-like DrawString: centered, no wrap, ellipsis trimming, clipped to rect, rotated by (cosA, sinA) around (ox, oy)
	void drawText( const U32& text, float px, float rx, float ry, float rw, float rh,
	               float ox, float oy, float cosA, float sinA, uint32_t color = 0xffffffff )
	{
		Font& F = Font::get();
		if( !F.ok || text.empty() || px <= 0 || rw <= 1 || rh <= 1 ) return;
		float sc  = stbtt_ScaleForMappingEmToPixels( &F.info, px );
		float pad = px / 6.f;
		U32 t      = text;
		float avail = rw - 2 * pad;
		float tw    = F.width( t, px );
		if( tw > avail )
		{
			U32 e   = stbtt_FindGlyphIndex( &F.info, 0x2026 ) ? U32{ 0x2026 } : U32{ '.', '.', '.' };
			float ew = F.width( e, px );
			while( !t.empty() && F.width( t, px ) + ew > avail ) t.pop_back();
			while( !t.empty() && t.back() == ' ' ) t.pop_back();
			t.insert( t.end(), e.begin(), e.end() );
			tw = F.width( t, px );
		}
		int mw = (int)std::ceil( rw ), mh = (int)std::ceil( rh );
		std::vector< float > mask( (size_t)mw * mh, 0.f );
		float lineH    = ( F.ascentEm + F.descentEm ) * px;
		float baseline = ( rh - lineH ) * 0.5f + F.ascentEm * px;
		float penX     = ( rw - tw ) * 0.5f;
		std::vector< unsigned char > g;
		for( uint32_t cpu : t )
		{
			int cp   = (int)cpu;
			float fx = penX - std::floor( penX ), fy = baseline - std::floor( baseline );
			int x0, y0, x1, y1;
			stbtt_GetCodepointBitmapBoxSubpixel( &F.info, cp, sc, sc, fx, fy, &x0, &y0, &x1, &y1 );
			int gw = x1 - x0, gh = y1 - y0;
			if( gw > 0 && gh > 0 )
			{
				g.assign( (size_t)gw * gh, 0 );
				stbtt_MakeCodepointBitmapSubpixel( &F.info, g.data(), gw, gh, gw, sc, sc, fx, fy, cp );
				int bx = (int)std::floor( penX ) + x0, by = (int)std::floor( baseline ) + y0;
				for( int yy = 0; yy < gh; yy++ )
				{
					int my = by + yy;
					if( my < 0 || my >= mh ) continue;
					for( int xx = 0; xx < gw; xx++ )
					{
						int mx = bx + xx;
						if( mx < 0 || mx >= mw ) continue;
						float& m = mask[ (size_t)my * mw + mx ];
						m        = std::min( 1.f, m + g[ (size_t)yy * gw + xx ] / 255.f );
					}
				}
			}
			penX += F.advance( cpu, sc );
		}
		float corners[ 4 ][ 2 ] = { { rx, ry }, { rx + rw, ry }, { rx, ry + rh }, { rx + rw, ry + rh } };
		float bx0 = 1e9f, by0 = 1e9f, bx1 = -1e9f, by1 = -1e9f;
		for( auto& c : corners )
		{
			float X = ox + c[ 0 ] * cosA - c[ 1 ] * sinA, Y = oy + c[ 0 ] * sinA + c[ 1 ] * cosA;
			bx0 = std::min( bx0, X ); bx1 = std::max( bx1, X ); by0 = std::min( by0, Y ); by1 = std::max( by1, Y );
		}
		auto sample = [&]( float u, float v ) -> float {
			u -= 0.5f; v -= 0.5f;
			int iu = (int)std::floor( u ), iv = (int)std::floor( v );
			float fu = u - iu, fv = v - iv;
			auto at = [&]( int a, int b ) -> float {
				if( a < 0 || b < 0 || a >= mw || b >= mh ) return 0.f;
				return mask[ (size_t)b * mw + a ];
			};
			return ( at( iu, iv ) * ( 1 - fu ) + at( iu + 1, iv ) * fu ) * ( 1 - fv ) +
			       ( at( iu, iv + 1 ) * ( 1 - fu ) + at( iu + 1, iv + 1 ) * fu ) * fv;
		};
		scan( bx0, by0, bx1, by1, [&]( float X, float Y ) {
			float dx = X - ox, dy = Y - oy;
			float lx = dx * cosA + dy * sinA, ly = -dx * sinA + dy * cosA;
			return sample( lx - rx, ly - ry );
		}, color );
	}

	// shrink font until it fits (original behaviour: down to 8 px), then draw
	void drawFitted( const U32& t, float size, float rx, float ry, float rw, float rh,
	                 float ox = 0, float oy = 0, float cosA = 1, float sinA = 0, uint32_t color = 0xffffffff )
	{
		if( size <= 7.f ) return;
		Font& F = Font::get();
		while( true )
		{
			float measured = F.width( t, size ) + size / 3.f;
			if( rw - 5.f >= measured || 8.f >= size ) break;
			size -= 1.f;
			if( !( size > 7.f ) ) return;
		}
		drawText( t, size, rx, ry, rw, rh, ox, oy, cosA, sinA, color );
	}
	// text with a soft drop shadow
	void drawFittedShadow( const U32& t, float size, float rx, float ry, float rw, float rh, uint32_t color = 0xffffffff )
	{
		float off = std::max( 2.f, size * 0.04f );
		drawFitted( t, size, rx + off, ry + off * 1.3f, rw, rh, 0, 0, 1, 0, 0x70000000 );
		drawFitted( t, size, rx, ry, rw, rh, 0, 0, 1, 0, color );
	}

	// stylised golden trophy, k = scale (k = 1 -> about 210 px tall), (cx, cy) = centre of the cup
	void drawTrophy( float cx, float cy, float k )
	{
		const uint32_t g1 = 0xfff6c445, g2 = 0xffd99a1c, g3 = 0xffffe58f, navy = 0xff454d6e, navyD = 0xff343a55;
		fillRing( cx - 70 * k, cy - 50 * k, 34 * k, 21 * k, g2 );
		fillRing( cx + 70 * k, cy - 50 * k, 34 * k, 21 * k, g2 );
		fillEllipse( cx, cy - 78 * k, 76 * k, 104 * k, g1, 1 );
		fillEllipse( cx, cy - 78 * k, 76 * k, 16 * k, g2 );
		fillEllipse( cx, cy - 80 * k, 66 * k, 11 * k, 0xffb8800f );
		fillEllipse( cx - 34 * k, cy - 30 * k, 12 * k, 30 * k, g3 );
		fillRect( cx - 11 * k, cy + 18 * k, 22 * k, 34 * k, g2 );
		fillEllipse( cx, cy + 20 * k, 26 * k, 9 * k, g1 );
		fillRect( cx - 46 * k, cy + 48 * k, 92 * k, 16 * k, g1, 4 * k );
		fillRect( cx - 62 * k, cy + 62 * k, 124 * k, 42 * k, navy, 6 * k );
		fillRect( cx - 62 * k, cy + 92 * k, 124 * k, 12 * k, navyD, 4 * k );
		fillRect( cx - 30 * k, cy + 72 * k, 60 * k, 14 * k, g1, 2 * k );
	}
};

// ---------------------------------------------------------------------------------------------
// List parsing. Accepts:
//  * "Name One, Name Two; Name Three" (one line, separated by , or ;)
//  * one name per line
//  * rows copied from Google Sheets / Excel (cells separated by TAB), e.g. "1 <TAB> Olena <TAB> Shevchuk"
//  * CSV files (cells separated by ; , or TAB)
// Table rows: numbering cells are dropped, first + last name cells are joined, a "full name" cell that already
// contains the other cells is used as is, and a header row (Name / Ім'я / Прізвище / ПІБ / №) is skipped.
// ---------------------------------------------------------------------------------------------
static std::string trimWs( const std::string& s )
{
	const char* ws = " \t\r\n\v\f\"";
	size_t b = s.find_first_not_of( ws ), e = s.find_last_not_of( ws );
	return b == std::string::npos ? std::string() : s.substr( b, e - b + 1 );
}
static bool isNumberCell( const std::string& c )
{
	if( c.empty() ) return true;
	for( char ch : c )
		if( !( ( ch >= '0' && ch <= '9' ) || ch == '.' || ch == ')' || ch == '#' || ch == '-' ) ) return false;
	return true;
}
static std::string lowerAscii( std::string s )
{
	for( auto& c : s ) c = (char)tolower( (unsigned char)c );
	return s;
}
static bool isHeaderRow( const std::vector< std::string >& cells )
{
	static const char* words[] = { "name", "first name", "last name", "full name", "surname", "participant", "participants",
	                               u8"ім'я", u8"імя", u8"ім’я", u8"прізвище", u8"повне ім'я", u8"повне ім’я", u8"піб", u8"учасник", u8"учасники",
	                               u8"имя", u8"фамилия", u8"фио", "№", "#", "no", "n",
	                               "data", "list", "phone", "phones", "email", "e-mail", "mail", "contacts", "tel",
	                               u8"дані", u8"данные", u8"список", u8"телефон", u8"телефони", u8"номер", u8"номер телефону",
	                               u8"пошта", u8"контакти", u8"контакты" };
	int hits = 0;
	for( auto& c : cells )
	{
		std::string l = lowerAscii( c );
		// lower-case the Cyrillic capitals we care about (UTF-8, 2 bytes)
		std::string o;
		U32 cp = utf8Decode( l );
		for( uint32_t ch : cp )
		{
			ch = lowerCp( ch );
			if( ch < 0x80 ) o += (char)ch;
			else if( ch < 0x800 ) { o += (char)( 0xC0 | ( ch >> 6 ) ); o += (char)( 0x80 | ( ch & 0x3F ) ); }
			else { o += (char)( 0xE0 | ( ch >> 12 ) ); o += (char)( 0x80 | ( ( ch >> 6 ) & 0x3F ) ); o += (char)( 0x80 | ( ch & 0x3F ) ); }
		}
		for( const char* w : words )
			if( o == w ) { hits++; break; }
	}
	return hits > 0 && hits * 2 >= (int)cells.size();
}
static std::string joinCells( const std::vector< std::string >& in )
{
	std::vector< std::string > cells;
	for( auto& c : in )
	{
		std::string t = trimWs( c );
		if( !isNumberCell( t ) ) cells.push_back( t );
	}
	if( cells.empty() ) return std::string();
	if( cells.size() == 1 ) return cells[ 0 ];
	// a cell that already holds all the others ("Olena Shevchuk" next to "Olena", "Shevchuk") wins
	for( auto& big : cells )
	{
		bool all = true;
		for( auto& c : cells )
			if( &c != &big && big.find( c ) == std::string::npos ) { all = false; break; }
		if( all ) return big;
	}
	std::string out;
	for( auto& c : cells ) { if( !out.empty() ) out += ' '; out += c; }
	return out;
}
// UTF-8 encode one code point
static void putUtf8( std::string& o, uint32_t ch )
{
	if( ch < 0x80 ) o += (char)ch;
	else if( ch < 0x800 ) { o += (char)( 0xC0 | ( ch >> 6 ) ); o += (char)( 0x80 | ( ch & 0x3F ) ); }
	else if( ch < 0x10000 ) { o += (char)( 0xE0 | ( ch >> 12 ) ); o += (char)( 0x80 | ( ( ch >> 6 ) & 0x3F ) ); o += (char)( 0x80 | ( ch & 0x3F ) ); }
	else { o += (char)( 0xF0 | ( ch >> 18 ) ); o += (char)( 0x80 | ( ( ch >> 12 ) & 0x3F ) ); o += (char)( 0x80 | ( ( ch >> 6 ) & 0x3F ) ); o += (char)( 0x80 | ( ch & 0x3F ) ); }
}
static bool isUpperCp( uint32_t c ) { return lowerCp( c ) != c; }
static bool isLowerCp( uint32_t c ) { return ( c >= 'a' && c <= 'z' ) || ( c >= 0x430 && c <= 0x45F ) || c == 0x491; }

// A table pasted into Resolume's one-line text field arrives flattened: rows joined by spaces and the
// TAB between first and last name removed ("МихайлоЯковенко ВеронікаСеменюк"), or, for a single
// "full name" column, "Олександр Коваленко Марія Бондаренко". Recover the people from that.
static bool unflattenPasted( const std::string& line, std::vector< std::string >& out )
{
	std::vector< U32 > tok;
	{
		U32 all = utf8Decode( line ), cur;
		for( uint32_t c : all )
		{
			if( c == ' ' || c == 0xA0 ) { if( !cur.empty() ) tok.push_back( cur ); cur.clear(); }
			else cur.push_back( c );
		}
		if( !cur.empty() ) tok.push_back( cur );
	}
	// drop row numbers ("1", "2", ...)
	std::vector< U32 > t;
	for( auto& w : tok )
	{
		bool num = true;
		for( uint32_t c : w ) if( !( c >= '0' && c <= '9' ) && c != '.' && c != ')' ) { num = false; break; }
		if( !num ) t.push_back( w );
	}
	if( t.size() < 2 ) return false;
	auto camelSplit = []( const U32& w ) {// "МихайлоЯковенко" -> "Михайло Яковенко"
		std::string o;
		for( size_t i = 0; i < w.size(); i++ )
		{
			if( i > 0 && isUpperCp( w[ i ] ) && isLowerCp( w[ i - 1 ] ) ) o += ' ';
			putUtf8( o, w[ i ] );
		}
		return o;
	};
	size_t camel = 0;
	for( auto& w : t )
		for( size_t i = 1; i < w.size(); i++ )
			if( isUpperCp( w[ i ] ) && isLowerCp( w[ i - 1 ] ) ) { camel++; break; }
	if( camel * 2 >= t.size() )
	{
		for( auto& w : t )
		{
			std::string p = camelSplit( w );
			// skip a flattened header row: "№", "Ім'яПрізвище", "Повне ім'я", ...
			std::vector< std::string > words;
			{
				std::string cur;
				for( char c : p ) { if( c == ' ' ) { if( !cur.empty() ) words.push_back( cur ); cur.clear(); } else cur += c; }
				if( !cur.empty() ) words.push_back( cur );
			}
			if( p == "#" || p == u8"№" || isHeaderRow( words ) ) continue;
			out.push_back( p );
		}
		return !out.empty();
	}
	// "First Last First Last ...": all words capitalised, an even number of them (4+) -> pairs
	bool allCap = true;
	for( auto& w : t ) if( w.empty() || !isUpperCp( w[ 0 ] ) ) { allCap = false; break; }
	if( allCap && t.size() >= 4 && t.size() % 2 == 0 )
	{
		for( size_t i = 0; i + 1 < t.size(); i += 2 )
		{
			std::string o;
			for( uint32_t c : t[ i ] ) putUtf8( o, c );
			o += ' ';
			for( uint32_t c : t[ i + 1 ] ) putUtf8( o, c );
			out.push_back( o );
		}
		return true;
	}
	return false;
}

// position (in bytes) where "...коваленкоМарія" switches from a lower-case to an upper-case letter (last one), or npos
static size_t lastCamelBreak( const std::string& t )
{
	U32 u = utf8Decode( t );
	size_t pos = std::string::npos, bytes = 0;
	std::string acc;
	for( size_t i = 0; i < u.size(); i++ )
	{
		if( i > 0 && isUpperCp( u[ i ] ) && isLowerCp( u[ i - 1 ] ) ) pos = acc.size();
		putUtf8( acc, u[ i ] );
	}
	(void)bytes;
	return pos;
}
// One line with TABs = a table whose line breaks became spaces ("A<TAB>B C<TAB>D E<TAB>F") or vanished.
// Split by TAB: every (k-1)-th cell holds "<last cell of a row> <first cell of the next row>".
// Find the column count k for which all those cells contain a space and split them at the last space.
static bool rebuildRows( const std::string& line, std::vector< std::vector< std::string > >& rows )
{
	std::vector< std::string > c;
	{
		std::string cur;
		for( char ch : line ) { if( ch == '\t' ) { c.push_back( cur ); cur.clear(); } else cur.push_back( ch ); }
		c.push_back( cur );
	}
	const size_t n = c.size();
	if( n < 3 ) return false;
	for( size_t k = 2; k <= 8; k++ )
	{
		if( ( n - 1 ) % ( k - 1 ) != 0 ) continue;
		bool ok = true;
		for( size_t j = k - 1; j < n - 1; j += k - 1 )
		{
			std::string t = trimWs( c[ j ] );
			if( t.find( ' ' ) == std::string::npos && lastCamelBreak( t ) == std::string::npos ) { ok = false; break; }
		}
		if( !ok ) continue;
		rows.clear();
		std::vector< std::string > row;
		for( size_t j = 0; j < n; j++ )
		{
			bool merged = j > 0 && j < n - 1 && j % ( k - 1 ) == 0;
			if( merged )
			{
				std::string t = trimWs( c[ j ] );
				size_t sp = t.find_last_of( ' ' ), cut, next;
				if( sp != std::string::npos ) { cut = sp; next = sp + 1; }
				else { cut = lastCamelBreak( t ); next = cut; }
				row.push_back( t.substr( 0, cut ) );
				rows.push_back( row );
				row.clear();
				row.push_back( t.substr( next ) );
			}
			else row.push_back( c[ j ] );
		}
		rows.push_back( row );
		return rows.size() >= 2;
	}
	return false;
}

// ---------------------------------------------------------------- phone numbers
// "+380 (67) 412-89-34", "0674128934", "380 674128934", "380674128934", "8 067 ..." -> one style
static std::string phoneDigits( const std::string& s )
{
	std::string d;
	for( char c : s ) if( c >= '0' && c <= '9' ) d += c;
	return d;
}
// only characters a phone number is written with, and at least one digit
static bool isPhoneToken( const std::string& t )
{
	if( t.empty() ) return false;
	bool dig = false;
	for( char c : t )
	{
		if( c >= '0' && c <= '9' ) dig = true;
		else if( !( c == '+' || c == '(' || c == ')' || c == '-' || c == '.' || c == '/' ) ) return false;
	}
	return dig;
}
static bool isPhoneCell( const std::string& c )
{
	std::string t = trimWs( c );
	if( t.empty() ) return false;
	std::string tok;
	for( char ch : t ) { if( ch == ' ' || ch == '\t' ) { if( !tok.empty() && !isPhoneToken( tok ) ) return false; tok.clear(); } else tok += ch; }
	if( !tok.empty() && !isPhoneToken( tok ) ) return false;
	size_t n = phoneDigits( t ).size();
	return n >= 9 && n <= 15;
}
// "name@domain.tld"
static bool isEmailToken( const std::string& t )
{
	size_t at = t.find( '@' );
	return at != std::string::npos && at > 0 && t.find( '.', at + 2 ) != std::string::npos && t.find( '@', at + 1 ) == std::string::npos
	    && t.back() != '.';
}
static std::string formatPhone( const std::string& raw )
{
	std::string d = phoneDigits( raw );
	if( d.size() == 11 && d.compare( 0, 2, "80" ) == 0 ) d = "3" + d;    // 8 067 ... (old style)
	if( d.size() == 10 && d[ 0 ] == '0' ) d = "38" + d;                  // 067 ...
	if( d.size() == 9 && d[ 0 ] != '0' ) d = "380" + d;                  // 67 412 89 34
	if( d.size() == 12 && d.compare( 0, 3, "380" ) == 0 )
		return "+380 (" + d.substr( 3, 2 ) + ") " + d.substr( 5, 3 ) + "-" + d.substr( 8, 2 ) + "-" + d.substr( 10, 2 );
	// someone else's numbering plan: keep it as written, spaces tidied
	std::string o, t = trimWs( raw );
	for( char c : t ) { if( c == ' ' && !o.empty() && o.back() == ' ' ) continue; o += c; }
	return o;
}
// digits a number that starts like this one has in full (0 = unknown)
static size_t phoneTarget( const std::string& d, bool plus )
{
	if( d.size() >= 3 && d.compare( 0, 3, "380" ) == 0 ) return 12;
	if( d.size() >= 2 && d.compare( 0, 2, "38" ) == 0 && plus ) return 12;
	if( !d.empty() && d[ 0 ] == '0' ) return 10;
	if( d.size() >= 2 && d.compare( 0, 2, "80" ) == 0 && !plus ) return 11;
	return 0;
}
static bool isLetterCp( uint32_t c ) { return isUpperCp( c ) || isLowerCp( c ) || c == 0x456 || c == 0x457 || c == 0x454 || c == 0x406 || c == 0x407 || c == 0x404 || c == '\'' || c == 0x2019; }
static bool isPhoneCp( uint32_t c ) { return ( c >= '0' && c <= '9' ) || c == '+' || c == '(' || c == ')' || c == '-'; }
// cells glued together when a host drops the TABs: "1ОлександрКоваленко+380 (67) 412-89-34oleksandr@gmail.com"
// -> "1 Олександр Коваленко +380 (67) 412-89-34 oleksandr@gmail.com". Only used when such glue is present.
static std::string deglue( const std::string& text )
{
	U32 u = utf8Decode( text );
	bool glued = false;
	for( size_t i = 1; i < u.size(); i++ )
		if( ( isLetterCp( u[ i - 1 ] ) && u[ i ] == '+' ) || ( u[ i - 1 ] >= '0' && u[ i - 1 ] <= '9' && u[ i ] >= 0x400 && u[ i ] < 0x500 ) ) { glued = true; break; }
	std::vector< bool > cut( u.size() + 1, false );
	for( size_t i = 1; i < u.size() && glued; i++ )
	{
		uint32_t a = u[ i - 1 ], b = u[ i ];
		bool ad = a >= '0' && a <= '9';
		if( isLetterCp( a ) && ( b == '+' || ( b >= '0' && b <= '9' && a >= 0x400 ) ) ) cut[ i ] = true;   // Коваленко|+380
		else if( ad && b >= 0x400 && b < 0x500 ) cut[ i ] = true;                                         // 1|Олександр
		else if( isLowerCp( a ) && isUpperCp( b ) ) cut[ i ] = true;                                       // Олександр|Коваленко
		else if( ( a == ')' || a == '.' ) && b >= 0x400 && b < 0x500 ) cut[ i ] = true;
	}
	// a phone glued to an e-mail: "...89-34oleksandr@..." -> cut where the digits end
	for( size_t i = 0; i < u.size(); i++ )
	{
		if( u[ i ] != '@' ) continue;
		size_t st = i;
		while( st > 0 && u[ st - 1 ] != ' ' && !cut[ st ] ) st--;
		// st = start of the token holding '@'; phone characters at its front belong to the number before
		size_t j = st;
		while( j < i && isPhoneCp( u[ j ] ) ) j++;
		if( j > st && j < i && ( u[ j - 1 ] >= '0' && u[ j - 1 ] <= '9' ) && isLetterCp( u[ j ] ) )
		{
			size_t dg = 0;
			bool dash = false;
			for( size_t k = st; k < j; k++ ) { if( u[ k ] >= '0' && u[ k ] <= '9' ) dg++; else dash = true; }
			// the end of a number ("412-89-34", "34") or a whole number glued on; "2001kate@" stays whole
			if( dash || dg <= 2 || dg >= 9 ) cut[ j ] = true;
		}
	}
	bool any = false;
	for( bool c : cut ) any = any || c;
	if( !any ) return text;
	std::string o;
	for( size_t i = 0; i < u.size(); i++ ) { if( cut[ i ] && !o.empty() && o.back() != ' ' ) o += ' '; putUtf8( o, u[ i ] ); }
	return o;
}
// common first names: tell "Анна" + "Олійник Максим" apart when Resolume 6 squeezed the lines into one
static bool isFirstName( const std::string& w )
{
	static const std::set< std::string > names = { u8"andrii", u8"anna", u8"artem", u8"barbara", u8"charles", u8"david", u8"dmytro", u8"elizabeth", u8"iryna", u8"james", u8"jennifer", u8"jessica", u8"john", u8"joseph", u8"karen", u8"linda", u8"maksym", u8"maria", u8"mary", u8"michael", u8"mykhailo", u8"nazar", u8"oleksandr", u8"olena", u8"patricia", u8"richard", u8"robert", u8"sarah", u8"serhii", u8"sofia", u8"susan", u8"taras", u8"thomas", u8"william", u8"yulia", u8"александр", u8"александра", u8"алексей", u8"алина", u8"алла", u8"аліна", u8"андрей", u8"андрій", u8"анна", u8"антон", u8"аня", u8"артем", u8"артур", u8"артём", u8"богдан", u8"богдана", u8"борис", u8"в'ячеслав", u8"вʼячеслав", u8"вадим", u8"валентин", u8"валентина", u8"валерий", u8"валерия", u8"валерій", u8"валерія", u8"василий", u8"василь", u8"вероніка", u8"виктор", u8"виктория", u8"виталий", u8"влад", u8"владимир", u8"владислав", u8"володимир", u8"вячеслав", u8"вікентій", u8"віктор", u8"вікторія", u8"віталій", u8"галина", u8"ганна", u8"давид", u8"данило", u8"даниїл", u8"дар'я", u8"дарʼя", u8"дарина", u8"дарья", u8"денис", u8"диана", u8"дмитрий", u8"дмитро", u8"діана", u8"ева", u8"евгений", u8"евгения", u8"едуард", u8"екатерина", u8"елена", u8"елизавета", u8"емілія", u8"жанна", u8"захар", u8"злата", u8"зоряна", u8"иван", u8"игорь", u8"илья", u8"ирина", u8"карина", u8"каріна", u8"катерина", u8"кирилл", u8"кирило", u8"константин", u8"костянтин", u8"ксения", u8"ксенія", u8"лариса", u8"леонид", u8"леонід", u8"лилия", u8"любов", u8"любовь", u8"людмила", u8"лілія", u8"максим", u8"мар'яна", u8"маргарита", u8"марина", u8"мария", u8"марко", u8"марія", u8"матвій", u8"мирон", u8"мирослав", u8"михаил", u8"михайло", u8"міла", u8"мілана", u8"надежда", u8"надія", u8"назар", u8"наталья", u8"наталя", u8"наталія", u8"никита", u8"нина", u8"нікіта", u8"ніна", u8"оксана", u8"олег", u8"олександр", u8"олександра", u8"олексій", u8"олена", u8"ольга", u8"остап", u8"павел", u8"павло", u8"петр", u8"петро", u8"платон", u8"полина", u8"поліна", u8"пётр", u8"роман", u8"ростислав", u8"руслан", u8"светлана", u8"світлана", u8"сергей", u8"сергій", u8"соломія", u8"софия", u8"софія", u8"станислав", u8"станіслав", u8"степан", u8"тарас", u8"татьяна", u8"тетяна", u8"тимофей", u8"тимофій", u8"тимур", u8"уляна", u8"федір", u8"христина", u8"юлия", u8"юлія", u8"юрий", u8"юрій", u8"яна", u8"ярослав", u8"ярослава", u8"єва", u8"євген", u8"євгеній", u8"євгенія", u8"єлизавета", u8"іван", u8"ігор", u8"ілля", u8"інеса", u8"інна", u8"ірина" };
	std::string o;
	for( uint32_t c : utf8Decode( w ) ) putUtf8( o, lowerCp( c ) );
	for( auto& ch : o ) ch = (char)std::tolower( (unsigned char)ch );
	return names.count( o ) > 0;
}
static bool isPatronymic( const std::string& w )
{
	static const char* suf[] = { u8"ович", u8"евич", u8"йович", u8"івна", u8"ївна", u8"овна", u8"евна", u8"ична" };
	for( const char* s : suf )
	{
		size_t n = std::strlen( s );
		if( w.size() > n && w.compare( w.size() - n, n, s ) == 0 ) return true;
	}
	return false;
}
// Read the text as phone numbers, possibly with names: a pasted column of numbers (line breaks may have
// become spaces), or a flattened table "1 Olena Shevchuk +380 (67) 412-89-34 2 Andrii ...".
// Returns false when the text is not that, so the name parser can have a go.
static bool parsePhones( const std::string& rawText, std::vector< std::string >& out )
{
	const std::string text = deglue( rawText );
	// tokens; "\n" marks a hard break (line break, comma, semicolon, TAB)
	std::vector< std::string > tok;
	{
		std::string cur;
		auto push = [&]() { if( !cur.empty() ) tok.push_back( cur ); cur.clear(); };
		for( size_t i = 0; i < text.size(); i++ )
		{
			unsigned char c = (unsigned char)text[ i ];
			if( c == ' ' ) push();
			else if( c == 0xC2 && i + 1 < text.size() && (unsigned char)text[ i + 1 ] == 0xA0 ) { push(); i++; }
			else if( c == '\t' ) { push(); tok.push_back( "\t" ); }// next cell of the same row
			else if( c == '\n' || c == ',' || c == ';' ) { push(); tok.push_back( "\n" ); }
			else cur += (char)c;
		}
		push();
	}
	struct Item { bool phone; std::string text; };
	std::vector< Item > items;
	std::string cur, curD;
	bool curPlus = false;
	auto finish = [&]() {
		if( cur.empty() ) return;
		if( curD.size() >= 9 && curD.size() <= 15 ) items.push_back( { true, cur } );
		else items.push_back( { false, cur } );// too short: a row number or a stray figure
		cur.clear(); curD.clear(); curPlus = false;
	};
	for( size_t i = 0; i < tok.size(); i++ )
	{
		const std::string& t = tok[ i ];
		if( t == "\n" ) { finish(); items.push_back( { false, "\n" } ); continue; }
		if( t == "\t" ) { finish(); continue; }
		if( isEmailToken( t ) ) { finish(); items.push_back( { true, t } ); continue; }
		if( !isPhoneToken( t ) ) { finish(); items.push_back( { false, t } ); continue; }
		std::string d = phoneDigits( t );
		bool plus = t[ 0 ] == '+';
		if( !cur.empty() )
		{
			size_t target = phoneTarget( curD, curPlus );
			bool full = target ? curD.size() >= target : ( curD.size() >= 9 && ( plus || d.size() >= 7 ) );
			if( plus || full || ( target && curD.size() + d.size() > target ) ) finish();
		}
		if( cur.empty() )
		{
			// "1", "2" ... in front of a number is a row number, not its start ("38"/"380"/"0.." are starts)
			bool rowNo = !plus && d.size() <= 3 && d[ 0 ] != '0' && d != "38" && d != "380" && d != "8";
			if( rowNo && i + 1 < tok.size() && tok[ i + 1 ] != "\n" && isPhoneToken( tok[ i + 1 ] ) ) { items.push_back( { false, t } ); continue; }
			curPlus = plus;
		}
		if( !cur.empty() ) cur += ' ';
		cur += t;
		curD += d;
	}
	finish();

	// contacts with no words between them belong to one row, unless the same kind comes again
	// ("+380.. mail@.. +380.. mail@.." = two rows); the first contact of a row stands for it.
	// The words before each row's contacts are kept line by line (lines[k][line][word]).
	typedef std::vector< std::vector< std::string > > Lines;
	bool rowNumbers = false;
	std::vector< std::string > first;
	std::vector< Lines > lines( 1 );
	{
		int kinds = 0;
		bool inGroup = false;
		auto newLine = [ & ]() { if( lines.back().empty() || !lines.back().back().empty() ) lines.back().push_back( {} ); };
		lines.back().push_back( {} );
		for( auto& it : items )
		{
			if( it.phone )
			{
				int k = isEmailToken( it.text ) ? 2 : 1;
				if( inGroup && !( kinds & k ) ) { kinds |= k; continue; }
				first.push_back( it.text );
				lines.push_back( Lines( 1 ) );
				kinds = k;
				inGroup = true;
				continue;
			}
			if( it.text == "\n" ) { newLine(); continue; }
			inGroup = false;
			if( isNumberCell( it.text ) ) { lines.back() = Lines( 1 ); rowNumbers = true; continue; }// a row number starts a new row
			lines.back().back().push_back( it.text );
		}
		for( auto& r : lines ) r.erase( std::remove_if( r.begin(), r.end(), []( const std::vector< std::string >& l ) { return l.empty(); } ), r.end() );
	}
	const size_t phones = first.size();
	if( phones == 0 ) return false;
	auto contact = []( const std::string& c ) { return isEmailToken( c ) ? c : formatPhone( c ); };
	// a header line in front of everything ("Данные", "Телефон", "Ім'я Прізвище Телефон")
	if( lines[ 0 ].size() > 1 && isHeaderRow( lines[ 0 ].front() ) ) lines[ 0 ].erase( lines[ 0 ].begin() );
	bool headerWords = false;// header words left in front of the first name ("Ім'я та прізвище ...")
	if( lines[ 0 ].size() == 1 )
	{
		auto& l = lines[ 0 ][ 0 ];// one flattened line: drop leading header words ("Данные Олександр ...")
		size_t h = 0;
		while( h < l.size() && isHeaderRow( std::vector< std::string >{ l[ h ] } ) ) h++;
		l.erase( l.begin(), l.begin() + h );
		for( auto& w : l ) if( isHeaderRow( std::vector< std::string >{ w } ) ) headerWords = true;
		if( l.empty() ) lines[ 0 ].clear();
	}
	std::vector< std::vector< std::string > > runs;// all words before row k
	for( auto& r : lines )
	{
		runs.push_back( {} );
		for( auto& l : r ) runs.back().insert( runs.back().end(), l.begin(), l.end() );
	}
	// the people in a stretch of words: a line of 2+ words is one person, two one-word lines in a row
	// are first + last name ("Олександр" / "Коваленко"), a long run without line breaks is split in pairs
	auto people = []( const Lines& r ) {
		std::vector< std::string > o;
		std::string pend;
		auto joinW = []( const std::vector< std::string >& w, size_t a, size_t b ) {
			std::string x;
			for( size_t i = a; i < b; i++ ) { if( !x.empty() ) x += ' '; x += w[ i ]; }
			return x;
		};
		for( auto& l : r )
		{
			if( l.size() == 1 )
			{
				if( pend.empty() ) pend = l[ 0 ];
				else { o.push_back( pend + " " + l[ 0 ] ); pend.clear(); }
				continue;
			}
			if( !pend.empty() ) { o.push_back( pend ); pend.clear(); }
			// three words, no patronymic, first and last are first names: "Анна Олійник Максим" = two people
			if( l.size() == 3 && r.size() == 1 && isFirstName( l[ 0 ] ) && isFirstName( l[ 2 ] ) && !isFirstName( l[ 1 ] )
			    && !isPatronymic( l[ 1 ] ) && !isPatronymic( l[ 2 ] ) )
			{
				o.push_back( l[ 0 ] );
				o.push_back( joinW( l, 1, 3 ) );
				continue;
			}
			if( l.size() <= 3 || r.size() > 1 ) { o.push_back( joinW( l, 0, l.size() ) ); continue; }
			std::vector< std::string > rev;// one flattened line: pairs, counted from the end
			size_t e = l.size();
			while( e >= 2 ) { rev.push_back( joinW( l, e - 2, e ) ); e -= 2; }
			if( e == 1 ) rev.push_back( l[ 0 ] );
			o.insert( o.end(), rev.rbegin(), rev.rend() );
		}
		if( !pend.empty() ) o.push_back( pend );
		return o;
	};

	size_t inner = 0;// names after the first number
	for( size_t k = 1; k < phones; k++ ) if( !runs[ k ].empty() ) inner++;
	bool trailing = !runs[ phones ].empty();

	out.clear();
	if( inner == 0 && !trailing && people( lines[ 0 ] ).size() <= 1 )
	{
		// numbers only; words in front of the first one are a header ("Номер телефону")
		for( auto& c : first ) out.push_back( contact( c ) );
		return true;
	}
	auto join = []( const std::vector< std::string >& w, size_t keep ) {
		std::string s;
		for( size_t i = w.size() > keep ? w.size() - keep : 0; i < w.size(); i++ ) { if( !s.empty() ) s += ' '; s += w[ i ]; }
		return s;
	};
	// One column / a plain list (no table cells, no row numbers, no e-mails): every line is a participant,
	// numbers included ("Олена Шевчук" / "+380 ..." / "Тетяна" / "(068) ...").
	// In a table a row's number belongs to the name in the same row.
	bool emails = false;
	for( auto& c : first ) emails = emails || isEmailToken( c );
	const bool table = rawText.find( '\t' ) != std::string::npos || rowNumbers || emails;
	if( !table )
	{
		for( size_t k = 0; k <= phones; k++ )
		{
			for( auto& p : people( lines[ k ] ) ) out.push_back( p );
			if( k < phones ) out.push_back( contact( first[ k ] ) );
		}
		return true;
	}
	bool onePerRow = true;// every stretch between numbers holds exactly one person
	for( size_t k = 1; k < phones; k++ ) if( people( lines[ k ] ).size() != 1 ) { onePerRow = false; break; }
	// name, then number: "Olena Shevchuk +380 ... Andrii Melnyk +380 ..."
	if( onePerRow && inner == phones - 1 && !runs[ 0 ].empty() && runs[ phones ].size() <= 1 && ( people( lines[ 0 ] ).size() <= 1 || headerWords ) )
	{
		// a header row without row numbers leaves extra words in front of the first name: keep as many
		// words as the next name has ("Ім'я та прізвище Номер телефону Олександр Коваленко")
		size_t typical = phones > 1 ? runs[ 1 ].size() : runs[ 0 ].size();
		for( size_t k = 0; k < phones; k++ )
			out.push_back( join( runs[ k ], k == 0 && runs[ 0 ].size() > typical + 1 ? typical : runs[ k ].size() ) );
		return true;
	}
	// number first, then the name: "+380 ... Olena Shevchuk +380 ... Andrii ..."
	if( runs[ 0 ].empty() || ( isHeaderRow( runs[ 0 ] ) ) )
	{
		bool ok = true;
		for( size_t k = 1; k <= phones; k++ ) if( people( lines[ k ] ).size() != 1 ) { ok = false; break; }
		if( ok )
		{
			for( size_t k = 1; k <= phones; k++ ) out.push_back( join( runs[ k ], runs[ k ].size() ) );
			return true;
		}
	}
	// a mixed list: names (some split over two lines, some without a number) and numbers in between.
	// Everyone is a participant; a number with no name in front of it stands for its owner.
	for( size_t k = 0; k <= phones; k++ )
	{
		auto ppl = people( lines[ k ] );
		if( ppl.empty() && k < phones ) out.push_back( contact( first[ k ] ) );
		for( auto& p : ppl ) out.push_back( p );
	}
	return true;
}

// "1-100", "1 – 100", "1..100", "1 to 100", "від 1 до 100", "from 1 to 100" (at most 100000 numbers)
static bool parseRange( const std::string& text, long long& a, long long& b )
{
	std::vector< std::string > w;// words, with digits and separators split apart
	{
		U32 u = utf8Decode( trimWs( text ) );
		std::string cur;
		int kind = 0;// 1 digits, 2 other
		auto push = [ & ]() { if( !cur.empty() ) w.push_back( cur ); cur.clear(); };
		for( uint32_t c : u )
		{
			if( c == ' ' || c == '\n' || c == '\t' || c == 0xA0 ) { push(); kind = 0; continue; }
			int k = ( c >= '0' && c <= '9' ) ? 1 : 2;
			if( k != kind ) push();
			kind = k;
			putUtf8( cur, lowerCp( c ) );
		}
		push();
	}
	if( w.empty() || w.size() > 5 ) return false;
	size_t i = 0;
	if( w[ i ] == u8"від" || w[ i ] == "from" || w[ i ] == u8"от" || w[ i ] == u8"з" ) i++;
	auto num = [ & ]( long long& v ) {
		if( i >= w.size() || w[ i ].size() > 9 || !( w[ i ][ 0 ] >= '0' && w[ i ][ 0 ] <= '9' ) ) return false;
		v = std::atoll( w[ i ].c_str() );
		i++;
		return true;
	};
	if( !num( a ) || i >= w.size() ) return false;
	static const char* seps[] = { "-", u8"–", u8"—", "..", "...", u8"…", "to", u8"до", ":" };
	bool sep = false;
	for( const char* sp : seps ) if( w[ i ] == sp ) sep = true;
	if( !sep ) return false;
	i++;
	if( !num( b ) || i != w.size() ) return false;
	if( b < a ) std::swap( a, b );
	return b - a < 100000;
}

static std::vector< std::string > parseNameList( std::string text, bool csv )
{
	std::vector< std::string > names;
	// any line-break-like character becomes '\n' (some hosts turn pasted line breaks into other codes)
	{
		U32 all = utf8Decode( text );
		std::string o;
		for( uint32_t c : all )
		{
			if( c == '\r' || c == 0x2028 || c == 0x2029 || c == 0x85 || c == 0x0B || c == 0x0C || ( c < 0x20 && c != '\t' && c != '\n' ) ) c = '\n';
			putUtf8( o, c );
		}
		text = o;
	}
	{
		// a number range: "1-100", "1 – 100", "1..100", "від 1 до 100", "from 1 to 100" -> 1, 2, ... 100
		long long a, b;
		if( parseRange( text, a, b ) )
		{
			std::vector< std::string > nums;
			for( long long v = a; v <= b; v++ ) nums.push_back( std::to_string( v ) );
			return nums;
		}
	}
	{
		// phone numbers (alone or next to names), even when line breaks were lost
		std::vector< std::string > ph;
		if( parsePhones( text, ph ) && !ph.empty() ) return ph;
	}
	{
		std::string t = trimWs( text );
		if( !csv && !t.empty() && t.find_first_of( ",;\n\t" ) == std::string::npos )
		{
			std::vector< std::string > un;
			if( unflattenPasted( t, un ) ) return un;
		}
	}
	{
		std::string t = trimWs( text );
		std::vector< std::vector< std::string > > rows;
		if( !csv && t.find( '\n' ) == std::string::npos && t.find( '\t' ) != std::string::npos && rebuildRows( t, rows ) )
		{
			bool first = true;
			for( auto& r : rows )
			{
				if( first && isHeaderRow( r ) ) { first = false; continue; }
				first = false;
				std::string nm = joinCells( r );
				if( !nm.empty() ) names.push_back( nm );
			}
			return names;
		}
	}
	bool table = csv || text.find( '\t' ) != std::string::npos;
	std::vector< std::string > lines;
	{
		std::string cur;
		for( char c : text ) { if( c == '\n' ) { lines.push_back( cur ); cur.clear(); } else cur.push_back( c ); }
		lines.push_back( cur );
	}
	bool first = true;
	for( auto& line : lines )
	{
		if( trimWs( line ).empty() ) continue;
		if( table )
		{
			std::vector< std::string > cells;
			std::string cur;
			for( char c : line )
			{
				bool sepc = c == '\t' || ( csv && ( c == ';' || c == ',' ) );
				if( sepc ) { cells.push_back( cur ); cur.clear(); } else cur.push_back( c );
			}
			cells.push_back( cur );
			if( first && isHeaderRow( cells ) ) { first = false; continue; }
			first = false;
			std::string n = joinCells( cells );
			if( !n.empty() ) names.push_back( n );
		}
		else
		{
			std::string cur;
			auto flush = [&]() { std::string t = trimWs( cur ); if( !t.empty() && !isNumberCell( t ) ) names.push_back( t ); cur.clear(); };
			for( char c : line ) { if( c == ',' || c == ';' ) flush(); else cur.push_back( c ); }
			flush();
		}
	}
	// "1. Olena" / "1) Olena" numbering in plain lists
	for( auto& n : names )
	{
		size_t i = 0;
		while( i < n.size() && n[ i ] >= '0' && n[ i ] <= '9' ) i++;
		if( i > 0 && i < n.size() && ( n[ i ] == '.' || n[ i ] == ')' ) ) n = trimWs( n.substr( i + 1 ) );
	}
	return names;
}

// emoji sheets -> one premultiplied BGRA atlas
static void buildEmojiAtlas( std::vector< uint32_t >& atlas )
{
	atlas.assign( (size_t)ATLAS_W * ATLAS_H, 0u );
	for( int e = 0; e < EMOJI_COUNT; e++ )
	{
		int w, h, ch;
		unsigned char* p = stbi_load_from_memory( EMOJI_SHEETS[ e ].png, (int)EMOJI_SHEETS[ e ].size, &w, &h, &ch, 4 );
		if( !p ) continue;
		int ox = ( e % 4 ) * 768, oy = ( e / 4 ) * 768;
		for( int y = 0; y < h && y < 768; y++ )
			for( int x = 0; x < w && x < 768; x++ )
			{
				const unsigned char* q = p + ( (size_t)y * w + x ) * 4;
				unsigned a = q[ 3 ];
				unsigned r = q[ 0 ] * a / 255, g = q[ 1 ] * a / 255, b = q[ 2 ] * a / 255;
				atlas[ (size_t)( oy + y ) * ATLAS_W + ox + x ] = ( a << 24 ) | ( r << 16 ) | ( g << 8 ) | b;
			}
		stbi_image_free( p );
	}
}

// ---------------------------------------------------------------------------------------------
// Plugin
// ---------------------------------------------------------------------------------------------
// Photos are decoded on a worker thread: hundreds of camera pictures decoded at once would stall the
// host for many seconds. A picture that is not ready yet is drawn as an empty frame and filled in later.
class PhotoLoader
{
public:
	PhotoLoader() { th = std::thread( [ this ] { loop(); } ); }
	~PhotoLoader()
	{
		{ std::lock_guard< std::mutex > l( m ); stop = true; }
		cv.notify_all();
		if( th.joinable() ) th.join();
	}
	// the picture if it is decoded; otherwise asks for it before everything else and returns null
	std::shared_ptr< Image > get( const std::string& p )
	{
		if( p.empty() ) return nullptr;
		std::lock_guard< std::mutex > l( m );
		auto it = done.find( p );
		if( it != done.end() ) return it->second;
		front( p );
		return nullptr;
	}
	// ask for pictures ahead of time (urgent: in this order, before the rest of the queue)
	void prefetch( const std::vector< std::string >& paths, bool urgent )
	{
		std::lock_guard< std::mutex > l( m );
		if( urgent )
			for( auto i = paths.rbegin(); i != paths.rend(); ++i ) { if( !i->empty() && !done.count( *i ) ) front( *i ); }
		else
			for( auto& p : paths )
				if( !p.empty() && !done.count( p ) && !queued.count( p ) ) { queued.insert( p ); q.push_back( p ); }
		cv.notify_one();
	}
	// forget pictures nobody uses any more; a new size limit reloads everything
	void keepOnly( const std::set< std::string >& paths, int maxSide )
	{
		std::lock_guard< std::mutex > l( m );
		if( maxSide != side ) { done.clear(); side = maxSide; }
		for( auto it = done.begin(); it != done.end(); ) it = paths.count( it->first ) ? std::next( it ) : done.erase( it );
		std::deque< std::string > nq;
		for( auto& p : q ) if( paths.count( p ) ) nq.push_back( p ); else queued.erase( p );
		q.swap( nq );
	}
	bool has( const std::string& p ) { std::lock_guard< std::mutex > l( m ); return done.count( p ) > 0; }
	unsigned generation() const { return gen.load(); }

private:
	void front( const std::string& p )
	{
		if( queued.count( p ) ) { auto it = std::find( q.begin(), q.end(), p ); if( it != q.end() ) q.erase( it ); }
		queued.insert( p );
		q.push_front( p );
		cv.notify_one();
	}
	void loop()
	{
		for( ;; )
		{
			std::string p;
			int s;
			{
				std::unique_lock< std::mutex > l( m );
				cv.wait( l, [ this ] { return stop || !q.empty(); } );
				if( stop ) return;
				p = q.front();
				q.pop_front();
				s = side;
			}
			auto img = loadImage( p, s );
			{
				std::lock_guard< std::mutex > l( m );
				queued.erase( p );
				if( s == side ) done[ p ] = img;// null = could not be read; not asked again
			}
			gen++;
		}
	}
	std::mutex m;
	std::condition_variable cv;
	std::deque< std::string > q;
	std::set< std::string > queued;
	std::map< std::string, std::shared_ptr< Image > > done;
	int side = 640;
	bool stop = false;
	std::atomic< unsigned > gen{ 0 };
	std::thread th;
};

struct Entry
{
	U32 name;
	std::string photo;// picture file, "" = none
};

class WheelOfFortune : public PluginBase
{
public:
	WheelOfFortune() : canvas( TEX ), card( CARD ), list( CARD )
	{
		SetMinInputs( 0 );
		SetMaxInputs( 0 );

		vals[ P_FONTSIZE ] = 0.5f; vals[ P_SHOWWINNER ] = 1.f; vals[ P_WINNERPOS ] = 0.f; vals[ P_CONFETTI ] = 1.f;
		vals[ P_REMOVEWINNER ] = 0.f; vals[ P_DURATION ] = 7.f; vals[ P_TURNS ] = 6.f; vals[ P_WHEELSIZE ] = 0.72f;
		vals[ P_POSX ] = 0.5f; vals[ P_POSY ] = 0.5f; vals[ P_PALETTE ] = 0.f; vals[ P_HUE ] = 0.f;
		vals[ P_BORDER ] = 0.2f; vals[ P_BACKGROUND ] = 0.f; vals[ P_LANGUAGE ] = 0.f; vals[ P_SOURCE ] = 0.f; vals[ P_SHOWLIST ] = 0.f; vals[ P_EMOJI ] = 1.f; vals[ P_SOUND ] = 0.f; vals[ P_VOLUME ] = 0.7f;
		participantsText = "Oleksandr, Mariia, Dmytro, Anna, Serhii, Olha, Andrii, Olena";

		// 1. List
		SetParamInfo( P_PARTICIPANTS, "Participants", FF_TYPE_TEXT, participantsText.c_str() );
#ifdef FFGL16
		// FFGL 1.6 (Resolume 6): no file pickers, option lists, ranges or groups
		SetParamInfo( P_TXTPATH, "TXT Path", FF_TYPE_TEXT, "" );
		SetParamInfo( P_PHOTOS, "Photo Folder", FF_TYPE_TEXT, "" );
#else
		SetFileParamInfo( P_TXTPATH, "TXT Path", { "txt", "csv" }, "" );
		SetFileParamInfo( P_PHOTOS, "Photo Folder", { "jpg", "jpeg", "png" }, "" );
#endif
		SetParamInfo( P_SOURCE, "Photos As List", FF_TYPE_BOOLEAN, false );
		// 2. Control
		SetParamInfo( P_SPINWHEEL, "Spin Wheel", FF_TYPE_EVENT, false );
		SetParamInfo( P_RANDOMIZE, "Randomize", FF_TYPE_EVENT, false );
		SetParamInfo( P_RESET, "Reset", FF_TYPE_EVENT, false );
		SetParamInfo( P_SHOWLIST, "Winners List", FF_TYPE_BOOLEAN, false );
		// 3. Options
		SetParamInfo( P_REMOVEWINNER, "No Repeats", FF_TYPE_BOOLEAN, false );
		SetParamInfo( P_SHOWWINNER, "Show Winner", FF_TYPE_BOOLEAN, true );
		SetParamInfo( P_WINNERPOS, "Banner On Top", FF_TYPE_BOOLEAN, false );
		SetParamInfo( P_CONFETTI, "Confetti", FF_TYPE_BOOLEAN, true );
		SetParamInfo( P_EMOJI, "Emoji", FF_TYPE_BOOLEAN, true );
		SetParamInfo( P_SOUND, "Sound", FF_TYPE_BOOLEAN, false );// off by default
		SetParamInfo( P_VOLUME, "Volume", FF_TYPE_STANDARD, 0.7f );
#ifdef FFGL16
		SetParamInfo( P_DURATION, "Duration", FF_TYPE_STANDARD, realToHost( P_DURATION, 7.f ) );
		SetParamInfo( P_TURNS, "Speed", FF_TYPE_STANDARD, realToHost( P_TURNS, 6.f ) );
#else
		SetParamInfo( P_DURATION, "Duration", FF_TYPE_STANDARD, 7.f );
		SetParamRange( P_DURATION, 2.f, 20.f );
		SetParamInfo( P_TURNS, "Speed", FF_TYPE_INTEGER, 6.f );
		SetParamRange( P_TURNS, 2.f, 12.f );
#endif
		// 4. Look
		SetParamInfo( P_WHEELSIZE, "Size", FF_TYPE_STANDARD, 0.72f );
		SetParamInfo( P_POSX, "Position X", FF_TYPE_STANDARD, 0.5f );
		SetParamInfo( P_POSY, "Position Y", FF_TYPE_STANDARD, 0.5f );
		SetParamInfo( P_FONTSIZE, "Font Size", FF_TYPE_STANDARD, 0.5f );
#ifdef FFGL16
		SetParamInfo( P_PALETTE, "Palette", FF_TYPE_STANDARD, 0.f );
#else
		addChoice( P_PALETTE, "Palette", { "Classic", "Luxury", "Mono", "Bright" }, "Palette" );
#endif
		SetParamInfo( P_HUE, "Hue Shift", FF_TYPE_STANDARD, 0.f );
		SetParamInfo( P_BORDER, "Sector Lines", FF_TYPE_STANDARD, 0.2f );
		SetParamInfo( P_BACKGROUND, "Background", FF_TYPE_STANDARD, 0.f );
		// 5. Language (last)
#ifdef FFGL16
		SetParamInfo( P_LANGUAGE, "Language", FF_TYPE_STANDARD, 0.f );// slider: left half Ukrainian, right half English
#else
		addChoice( P_LANGUAGE, "Language", { "Ukrainian", "English" }, "Language" );
		for( unsigned i : { P_PARTICIPANTS, P_TXTPATH, P_PHOTOS, P_SOURCE } ) SetParamGroup( i, "1. List" );
		for( unsigned i : { P_SPINWHEEL, P_RANDOMIZE, P_RESET, P_SHOWLIST } ) SetParamGroup( i, "2. Control" );
		for( unsigned i : { P_REMOVEWINNER, P_SHOWWINNER, P_WINNERPOS, P_CONFETTI, P_EMOJI, P_SOUND, P_VOLUME, P_DURATION, P_TURNS } ) SetParamGroup( i, "3. Options" );
		for( unsigned i : { P_WHEELSIZE, P_POSX, P_POSY, P_FONTSIZE, P_PALETTE, P_HUE, P_BORDER, P_BACKGROUND } ) SetParamGroup( i, "4. Look" );
		SetParamGroup( P_LANGUAGE, "5. Language" );
#endif

		// default folder: Documents/LuckySpin (participants.txt + Photos/)
		homeDir = luckyDir();
		ensureLuckyDir();

		rng.seed( std::random_device{}() );
		sfx::Engine::get().addUser();
	}

	~WheelOfFortune() override
	{
		sfx::Mixer::get().removeOwner( this );
		sfx::Engine::get().removeUser();
	}

	FFResult InitGL( const FFGLViewportStruct* vp ) override
	{
		vpW = (float)vp->width;
		vpH = (float)vp->height;
		if( !buildGL() ) { DeInitGL(); return FF_FAIL; }
		wheelDirty = overlayDirty = cardDirty = true;
		return FF_SUCCESS;
	}

#ifndef FFGL16
	FFResult Resize( const FFGLViewportStruct* vp ) override
	{
		vpW = (float)vp->width;
		vpH = (float)vp->height;
		return FF_SUCCESS;
	}
#endif

	FFResult DeInitGL() override
	{
		if( tex[ 0 ] || tex[ 1 ] || tex[ 2 ] || tex[ 3 ] || tex[ 4 ] ) glDeleteTextures( 5, tex );
		tex[ 0 ] = tex[ 1 ] = tex[ 2 ] = tex[ 3 ] = tex[ 4 ] = 0;
		if( vbo ) glDeleteBuffers( 1, &vbo );
#ifndef FFGL16
		if( vao ) glDeleteVertexArrays( 1, &vao );
#endif
		if( prog ) glDeleteProgram( prog );
		vbo = vao = prog = 0;
		return FF_SUCCESS;
	}

	FFResult ProcessOpenGL( ProcessOpenGLStruct* ) override
	{
		std::lock_guard< std::mutex > lock( mtx );
		if( !prog ) return FF_FAIL;
		const double now = nowSec();
		update( now );

		const bool rnd = randomizer();
		if( !rnd && wheelDirty ) { drawWheel(); upload( 0, canvas ); wheelDirty = false; }
		if( !rnd && overlayDirty ) { drawOverlay(); upload( 1, canvas ); overlayDirty = false; }
		if( rnd && cardDirty ) { drawCard(); upload( 2, card ); cardDirty = false; }
		const float la = listAlphaAt( now );
		if( listDirty && ( la > 0.f || vals[ P_SHOWLIST ] > 0.5f ) ) { drawList(); upload( 3, list ); listDirty = false; }

		float w = vpW, h = vpH;
		if( w <= 0 ) w = 1920;
		if( h <= 0 ) h = 1080;
		float m = std::max( std::min( w, h ), 1.f );
		const float s = sizeFactor();

		glUseProgram( prog );
		for( int i = 0; i < 5; i++ )
		{
			glActiveTexture( GL_TEXTURE0 + i );
			glBindTexture( GL_TEXTURE_2D, tex[ i ] );
		}
		glUniform1i( uWheel, 0 );
		glUniform1i( uOverlay, 1 );
		glUniform1i( uCard, 2 );
		glUniform1i( uList, 3 );
		glUniform1f( uListAlpha, la );
		glUniform1i( uEmo, 4 );
		{
			float A[ 32 ] = { 0 }, B[ 32 ] = { 0 }, Cc[ 32 ] = { 0 };
			int n = buildSprites( now, A, B, Cc );
			glUniform1i( uSprN, n );
			glUniform4fv( uSprA, 8, A );
			glUniform4fv( uSprB, 8, B );
			glUniform4fv( uSprC, 8, Cc );
		}
		glUniform2f( uAspect, w / m, h / m );
		glUniform2f( uPos, vals[ P_POSX ], vals[ P_POSY ] );
		glUniform1f( uScale, 1.8f );
		glUniform1f( uAngle, (float)angle );
		glUniform1f( uBg, vals[ P_BACKGROUND ] );
		glUniform1f( uCelebrate, ( !spinning && !freshView && winner >= 0 ) ? vals[ P_CONFETTI ] : 0.f );
		glUniform1f( uElapsed, (float)( now - celebrateStart ) );
		glUniform1i( uMode, rnd ? 1 : 0 );
		glUniform1f( uCardSize, s * 0.78f );
		glUniform1f( uTime, (float)std::fmod( now - t0, 10000.0 ) );
		glUniform1f( uPulse, pulseAmount( now ) );
		float ra[ 3 ], rb[ 3 ];
		rayColors( ra, rb );
		glUniform3f( uRayA, ra[ 0 ], ra[ 1 ], ra[ 2 ] );
		glUniform3f( uRayB, rb[ 0 ], rb[ 1 ], rb[ 2 ] );

#ifdef FFGL16
		static const float quad[] = { -1, -1, 0, 0, 1, -1, 1, 0, -1, 1, 0, 1, 1, 1, 1, 1 };
		glBindBuffer( GL_ARRAY_BUFFER, 0 );
		glEnableVertexAttribArray( 0 );
		glVertexAttribPointer( 0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof( float ), quad );
		glEnableVertexAttribArray( 1 );
		glVertexAttribPointer( 1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof( float ), quad + 2 );
		glDrawArrays( GL_TRIANGLE_STRIP, 0, 4 );
		glDisableVertexAttribArray( 0 );
		glDisableVertexAttribArray( 1 );
#else
		glBindVertexArray( vao );
		glDrawArrays( GL_TRIANGLE_STRIP, 0, 4 );
		glBindVertexArray( 0 );
#endif

		for( int i = 4; i >= 0; i-- )
		{
			glActiveTexture( GL_TEXTURE0 + i );
			glBindTexture( GL_TEXTURE_2D, 0 );
		}
		glUseProgram( 0 );
		return FF_SUCCESS;
	}

	FFResult SetFloatParameter( unsigned int index, float value ) override
	{
		std::lock_guard< std::mutex > lock( mtx );
		if( index >= P_COUNT || isTextParam( index ) ) return FF_FAIL;
		if( index == P_SPINWHEEL || index == P_RANDOMIZE )
		{
			if( pressed( index, value ) )
			{
				// 1st press of the other view's button: switch to that view (idle, with its title);
				// press it again to start the draw. A press during a running draw is ignored.
				if( !spinning && !spinRequested )
				{
					bool r = index == P_RANDOMIZE;
					if( modeRandom != r )
					{
						modeRandom = r;
						freshView  = true;
						if( soundOn() ) sfx::Mixer::get().play( sfx::Bank::get().viewSwitch, 0.6f );
						wheelDirty = overlayDirty = cardDirty = true;
					}
					else spinRequested = true;
				}
			}
			return FF_SUCCESS;
		}
		if( index == P_SHOWLIST )
		{
			bool on = value > 0.5f;
			if( on != ( vals[ P_SHOWLIST ] > 0.5f ) ) { vals[ P_SHOWLIST ] = on ? 1.f : 0.f; listToggle = nowSec(); listDirty = true; if( on ) freshView = false; }
			return FF_SUCCESS;
		}

		if( index == P_RESET ) { if( pressed( index, value ) ) resetRequested = true; return FF_SUCCESS; }
		if( std::isnan( value ) || std::isinf( value ) ) return FF_FAIL;
		value = hostToReal( index, value );
		{
			// hosts (Resolume) re-send every value each frame: do nothing unless it really changed,
			// otherwise the wheel / card / list would be redrawn and re-uploaded on every frame
			float nv;
			switch( index )
			{
			case P_DURATION: nv = std::round( std::clamp( value, 2.f, 20.f ) * 1000.f ) / 1000.f; break;
			case P_TURNS: nv = std::round( std::clamp( value, 2.f, 12.f ) ); break;
			case P_PALETTE: nv = std::round( std::clamp( value, 0.f, 3.f ) ); break;
			case P_WINNERPOS: case P_LANGUAGE: case P_EMOJI: case P_SOUND: case P_SOURCE:
				nv = std::round( std::clamp( value, 0.f, 1.f ) ); break;
			default: nv = std::round( std::clamp( value, 0.f, 1.f ) * 1000.f ) / 1000.f; break;
			}
			if( nv == vals[ index ] ) return FF_SUCCESS;
		}
		switch( index )
		{
		case P_DURATION: vals[ index ] = std::round( std::clamp( value, 2.f, 20.f ) * 1000.f ) / 1000.f; break;
		case P_TURNS: vals[ index ] = std::round( std::clamp( value, 2.f, 12.f ) ); break;
		case P_WINNERPOS:
		case P_LANGUAGE:
		case P_EMOJI:
			vals[ index ] = std::round( std::clamp( value, 0.f, 1.f ) );
			overlayDirty = cardDirty = wheelDirty = listDirty = true;
			break;
		case P_SOUND:
			vals[ index ] = std::round( std::clamp( value, 0.f, 1.f ) );
			if( vals[ index ] > 0.5f ) sfx::Engine::get().ensureOpen();
			else sfx::Mixer::get().setRoll( this, 0.f, 14.f );
			break;
		case P_SOURCE:
		{
			float v = std::round( std::clamp( value, 0.f, 1.f ) );
			if( v != vals[ index ] ) { vals[ index ] = v; participantsChanged = true; }
			break;
		}
		case P_PALETTE:
			vals[ index ] = std::round( std::clamp( value, 0.f, 3.f ) );
			wheelDirty    = true;
			break;
		default:
			vals[ index ] = std::round( std::clamp( value, 0.f, 1.f ) * 1000.f ) / 1000.f;
			if( index == P_FONTSIZE || index == P_WHEELSIZE || index == P_HUE || index == P_BORDER ) wheelDirty = true;
			if( index == P_SHOWWINNER || index == P_WHEELSIZE ) overlayDirty = true;
			if( index == P_FONTSIZE || index == P_SHOWWINNER ) cardDirty = true;
			break;
		}
		return FF_SUCCESS;
	}

	float GetFloatParameter( unsigned int index ) override
	{
		std::lock_guard< std::mutex > lock( mtx );
		if( index >= P_COUNT || isTextParam( index ) ) return 0.f;
		if( index == P_RESET || index == P_SPINWHEEL || index == P_RANDOMIZE ) return 0.f;
		return realToHost( index, vals[ index ] );
	}

	FFResult SetTextParameter( unsigned int index, const char* value ) override
	{
		std::lock_guard< std::mutex > lock( mtx );
		std::string v = value ? value : "";
		if( index == P_PARTICIPANTS )
		{
			if( v != participantsText || useFile ) { participantsText = v; useFile = false; useDefaultFile = false; participantsChanged = true; }
			return FF_SUCCESS;
		}
		if( index == P_TXTPATH )
		{
			v = cleanPath( v );
			bool nf = !v.empty();
			if( v != txtPath || nf != useFile ) { txtPath = v; useFile = nf; participantsChanged = true; }
			return FF_SUCCESS;
		}
		if( index == P_PHOTOS )
		{
			v = cleanPath( v );
			if( v != photoPath ) { photoPath = v; participantsChanged = true; }
			return FF_SUCCESS;
		}
		return FF_FAIL;
	}

	char* GetTextParameter( unsigned int index ) override
	{
		std::lock_guard< std::mutex > lock( mtx );
		static thread_local std::string buf;
		if( index == P_PARTICIPANTS ) buf = participantsText;
		else if( index == P_TXTPATH ) buf = txtPath;
		else if( index == P_PHOTOS ) buf = photoPath;
		else return nullptr;
		return const_cast< char* >( buf.c_str() );
	}

	char* GetParameterDisplay( unsigned int index ) override
	{
		if( isTextParam( index ) ) return GetTextParameter( index );
		static thread_local char d[ 32 ];
		float v;
		{
			std::lock_guard< std::mutex > lock( mtx );
			v = index < P_COUNT ? vals[ index ] : 0.f;
		}
		if( index == P_RESET || index == P_SPINWHEEL || index == P_RANDOMIZE ) return const_cast< char* >( "" );
		if( index == P_WINNERPOS || index == P_SOURCE || index == P_EMOJI || index == P_SOUND ) return const_cast< char* >( v > 0.5f ? "On" : "Off" );
		if( index == P_PALETTE ) { static const char* n[] = { "Classic", "Luxury", "Mono", "Bright" }; return const_cast< char* >( n[ std::clamp( (int)v, 0, 3 ) ] ); }
		if( index == P_DURATION ) { snprintf( d, sizeof d, "%.1f s", v ); return d; }
		if( index == P_TURNS ) { snprintf( d, sizeof d, "%.0f", v ); return d; }
		if( index == P_REMOVEWINNER || index == P_CONFETTI || index == P_SHOWWINNER || index == P_SHOWLIST ) return const_cast< char* >( v > 0.5f ? "On" : "Off" );
		if( index == P_LANGUAGE ) return const_cast< char* >( v > 0.5f ? "English" : "Ukrainian" );
		if( index == P_SOURCE ) return const_cast< char* >( v > 0.5f ? "Photos" : "Names" );
		if( index == P_TURNS || index == P_PALETTE || index == P_WINNERPOS ) snprintf( d, sizeof d, "%.0f", v );
		else snprintf( d, sizeof d, "%.3f", v );
		return d;
	}

#ifdef WOF_TEST
public:
	void testStep( double now ) { update( now ); }
	void testWheel( std::vector< uint32_t >& w, std::vector< uint32_t >& o ) { drawWheel(); w = canvas.px; drawOverlay(); o = canvas.px; }
	void testCard( std::vector< uint32_t >& c ) { drawCard(); c = card.px; }
	void testList( std::vector< uint32_t >& c ) { drawList(); c = list.px; }
	float tListAlpha( double now ) const { return listAlphaAt( now ); }
	int tShuffleIdx() const { return shuffleIdx; }
	static bool isTextParamPublic( unsigned i ) { return isTextParam( i ); }
	// what ProcessOpenGL would redraw this frame (CPU part only)
	int tFrameRedraw( std::vector< uint32_t >& a, std::vector< uint32_t >& b, std::vector< uint32_t >& c )
	{
		int n = 0;
		const bool rnd = randomizer();
		if( !rnd && wheelDirty ) { drawWheel(); wheelDirty = false; n++; }
		if( !rnd && overlayDirty ) { drawOverlay(); overlayDirty = false; n++; }
		if( rnd && cardDirty ) { drawCard(); cardDirty = false; n++; }
		if( listDirty && ( listAlphaAt( 0 ) > 0.f || vals[ P_SHOWLIST ] > 0.5f ) ) { drawList(); listDirty = false; n++; }
		return n;
	}
	int tSprites( double now, float* A, float* B, float* C ) { return buildSprites( now, A, B, C ); }
	bool tRandom() const { return modeRandom; }
	int tLastShown() const { return shuffleSeq.empty() ? -1 : shuffleSeq[ std::max( 0, shuffleIdx ) ]; }
	double tAngle() const { return angle; } int tWinner() const { return winner; } bool tSpinning() const { return spinning; }
	size_t tCount() const { return entries.size(); } float tPulse( double now ) const { return pulseAmount( now ); }
	float tCardSize() const { return sizeFactor() * 0.78f; }
	void tRays( float* a, float* b ) const { rayColors( a, b ); }
#endif

private:
	// ---- parameter helpers (FFGL 1.6 has only 0..1 sliders) ----
	// Resolume 7: drop-down list; Resolume 6: a checkbox (two choices)
	void addChoice( unsigned idx, const char* name, std::vector< const char* > items, const char* name6 )
	{
#ifdef FFGL16
		(void)items; (void)name;
		SetParamInfo( idx, name6, FF_TYPE_BOOLEAN, false );
#else
		(void)name6;
		SetOptionParamInfo( idx, name, (unsigned)items.size(), 0.f );
		for( unsigned i = 0; i < items.size(); i++ ) SetParamElementInfo( idx, i, items[ i ], (float)i );
#endif
	}
	static float hostToReal( unsigned idx, float v )
	{
#ifdef FFGL16
		switch( idx )
		{
		case P_DURATION: return 2.f + std::clamp( v, 0.f, 1.f ) * 18.f;
		case P_TURNS: return 2.f + std::round( std::clamp( v, 0.f, 1.f ) * 10.f );
		case P_PALETTE: return std::min( 3.f, std::floor( std::clamp( v, 0.f, 1.f ) * 4.f ) );
		case P_WINNERPOS: case P_LANGUAGE: case P_SOURCE: case P_EMOJI: case P_SOUND: return v > 0.5f ? 1.f : 0.f;
		default: return v;
		}
#else
		(void)idx;
		return v;
#endif
	}
	static float realToHost( unsigned idx, float v )
	{
#ifdef FFGL16
		switch( idx )
		{
		case P_DURATION: return ( v - 2.f ) / 18.f;
		case P_TURNS: return ( v - 2.f ) / 10.f;
		case P_PALETTE: return ( v + 0.5f ) / 4.f;
		default: return v;
		}
#else
		(void)idx;
		return v;
#endif
	}
	// strip quotes / spaces / file:// that come with pasted paths
	static std::string cleanPath( std::string v )
	{
		const char* ws = " \t\r\n\"'";
		size_t b = v.find_first_not_of( ws ), e = v.find_last_not_of( ws );
		v = b == std::string::npos ? std::string() : v.substr( b, e - b + 1 );
		if( v.rfind( "file://", 0 ) == 0 ) v = v.substr( 7 );
#ifndef _WIN32
		// "Copy" in Terminal-style paths escapes spaces: undo "\ "
		std::string o;
		for( size_t i = 0; i < v.size(); i++ )
		{
			if( v[ i ] == '\\' && i + 1 < v.size() && v[ i + 1 ] == ' ' ) continue;
			o.push_back( v[ i ] );
		}
		v = o;
#endif
		return v;
	}

	// ---- state ----
	std::mutex mtx;
	float vpW = 1920.f, vpH = 1080.f;
	float vals[ P_COUNT ] = {};
	std::string participantsText, txtPath, photoPath, titleText;
	bool modeRandom = false;        // current view: wheel or randomizer card (set by Spin Wheel / Randomize)
	bool freshView = false;
	// sound state
	int lastTickSector = INT32_MIN;
	double lastTickTime = -1e9;
	bool lastListTarget = false;
	bool soundOn() const { return vals[ P_SOUND ] > 0.5f; }         // just switched view: show it idle (no old result, no list) until the next draw
	std::string homeDir;            // Documents/LuckySpin
	bool useDefaultFile = false;    // participants come from Documents/LuckySpin/participants.txt
	long long defaultTxtTime = -2;  // last seen modification time of that file
	std::string photoSignature;     // names of the photos last seen in the photo folder
	double lastPoll = -1e9;
	bool useFile = false;
	std::vector< Entry > entries;
	struct Win
	{
		U32 name;
		std::string photo;
	};
	std::vector< Win > winners;// every winner since the last Reset, in order
	double listToggle = -1e9;
	float listA = 0.f;
	double lastUpdate = -1.0;
	bool listDirty = true;
	PhotoLoader photos;
	unsigned photoGen = 0;
	std::set< std::string > waiting;// pictures on screen that were not decoded yet when drawn
	std::shared_ptr< Image > photoOf( const std::string& p )
	{
		auto img = photos.get( p );
		if( !img && !p.empty() ) waiting.insert( p );
		return img;
	}
	int winner = -1;
	double angle = 0, spinStartAngle = 0, spinDelta = 0, spinDuration = 7, spinStartTime = 0, celebrateStart = -1e9;
	double t0 = nowSec(), lastTick = -1e9;
	bool spinning = false, spinRequested = false, resetRequested = false, participantsChanged = true;
	bool wheelDirty = true, overlayDirty = true, cardDirty = true;
	std::vector< int > shuffleSeq;
	std::vector< double > shuffleTimes;// seconds from the spin start when each name appears
	int shuffleIdx = -1;
	std::mt19937 rng;
	Canvas canvas, card, list;

	GLuint prog = 0, vao = 0, vbo = 0, tex[ 5 ] = { 0, 0, 0, 0, 0 };
	GLint uWheel = -1, uOverlay = -1, uCard = -1, uAspect = -1, uPos = -1, uScale = -1, uAngle = -1, uBg = -1, uCelebrate = -1, uElapsed = -1;
	GLint uMode = -1, uCardSize = -1, uTime = -1, uPulse = -1, uRayA = -1, uRayB = -1, uList = -1, uListAlpha = -1;
	GLint uEmo = -1, uSprN = -1, uSprA = -1, uSprB = -1, uSprC = -1;

	static double nowSec()
	{
		using namespace std::chrono;
		return duration< double >( steady_clock::now().time_since_epoch() ).count();
	}
	static double wrap2pi( double a )
	{
		a = std::fmod( a, 2 * M_PI );
		if( a < 0 ) a += 2 * M_PI;
		return a;
	}
	bool english() const { return vals[ P_LANGUAGE ] > 0.5f; }
	bool randomizer() const { return modeRandom; }
	// Buttons: hosts may send "1" several times for one click (Resolume 6 does), or never send "0".
	// A press counts only on a rising edge, or when "1" comes again after a pause of 0.35 s.
	float evLast[ P_COUNT ] = {};
	double evHigh[ P_COUNT ] = {};
	bool pressed( unsigned idx, float v )
	{
		const double now = nowSec();
		bool hi = v > 0.5f, fire = false;
		if( hi ) fire = evLast[ idx ] <= 0.5f || now - evHigh[ idx ] > 0.35;
		if( hi ) evHigh[ idx ] = now;
		evLast[ idx ] = v;
		return fire;
	}
	static bool isTextParam( unsigned i ) { return i == P_PARTICIPANTS || i == P_TXTPATH || i == P_PHOTOS; }
	// title on screen: the Title parameter, or the default for the language; a Title of only spaces hides it
	U32 titleFor( bool wheel ) const
	{
		if( !titleText.empty() )
		{
			if( titleText.find_first_not_of( " \t" ) == std::string::npos ) return U32();
			return utf8Decode( titleText );
		}
		if( english() ) return utf8Decode( wheel ? "WHEEL OF FORTUNE" : "RANDOMIZER" );
		return utf8Decode( wheel ? u8"КОЛЕСО ФОРТУНИ" : u8"РАНДОМАЙЗЕР" );
	}
	bool emojiOn() const { return vals[ P_EMOJI ] > 0.5f; }
	float sizeFactor() const { return ( vals[ P_WHEELSIZE ] * 1.15f + 0.25f ) / 1.8f; }
	float pulseAmount( double now ) const
	{
		double dt = now - lastTick;
		if( dt < 0 || dt > 1.5 ) return 0.f;
		float amp = ( !spinning && winner >= 0 ) ? 0.07f : 0.035f;
		return amp * (float)std::exp( -dt * 9.0 );
	}

	// ---- per-frame logic ----
	void update( double now )
	{
		if( !waiting.empty() && photos.generation() != photoGen )
		{
			// a picture that was missing on screen has arrived: draw it in
			photoGen = photos.generation();
			bool any = false;
			for( auto it = waiting.begin(); it != waiting.end(); )
				if( photos.has( *it ) ) { any = true; it = waiting.erase( it ); } else ++it;
			if( any ) overlayDirty = cardDirty = listDirty = true;
		}
		{
			double dt = lastUpdate < 0 ? 0.0 : std::clamp( now - lastUpdate, 0.0, 1.0 );
			lastUpdate = now;
			float step = (float)( dt / 0.5 );
			const bool lt = listTarget( now );
			listA = std::clamp( listA + ( lt ? step : -step ), 0.f, 1.f );
			if( lt && !lastListTarget && soundOn() ) sfx::Mixer::get().play( sfx::Bank::get().listShow, 0.7f );
			lastListTarget = lt;
			sfx::Mixer::get().setMaster( soundOn() ? vals[ P_VOLUME ] : 0.f );
		}
		if( resetRequested )
		{
			winners.clear();
			listDirty = true;
			rebuild();
			spinRequested = resetRequested = false;
		}
		pollFiles( now );
		if( participantsChanged && !spinning ) rebuild();
		if( spinRequested )
		{
			spinRequested = false;
			if( !spinning ) startSpin( now );
		}
		if( spinning )
		{
			double t = std::clamp( ( now - spinStartTime ) / spinDuration, 0.0, 1.0 );
			double e = t * t * t * ( t * ( t * 6.0 - 15.0 ) + 10.0 );
			angle    = spinStartAngle + e * spinDelta;
			if( soundOn() && !modeRandom && !entries.empty() )
			{
				// wheel: a click every time a sector boundary passes the pointer
				int sec = (int)std::floor( angle / ( 2 * M_PI / entries.size() ) );
				if( lastTickSector != INT32_MIN && sec != lastTickSector && now - lastTickTime > 0.028 )
				{
					float g = 0.55f + 0.15f * (float)( ( sec * 7919 ) % 10 ) / 10.f;
					sfx::Mixer::get().play( sfx::Bank::get().tick, g, 0.f, 0.94f + 0.12f * (float)( ( sec * 31 ) % 10 ) / 10.f );
					lastTickTime = now;
				}
				lastTickSector = sec;
			}
			if( !shuffleSeq.empty() )
			{
				double el = now - spinStartTime;
				int k = (int)( std::upper_bound( shuffleTimes.begin(), shuffleTimes.end(), el ) - shuffleTimes.begin() ) - 1;
				k = std::clamp( k, 0, (int)shuffleSeq.size() - 1 );
				if( k != shuffleIdx )
				{
					shuffleIdx = k;
					cardDirty  = true;
					lastTick   = now;
					if( soundOn() && modeRandom )
						sfx::Mixer::get().play( sfx::Bank::get().flip, 0.5f, 0.f, 0.96f + 0.08f * (float)( k % 5 ) / 5.f );
				}
			}
			if( t >= 1.0 )
			{
				angle    = wrap2pi( angle );
				spinning = false;
				overlayDirty = cardDirty = true;
				celebrateStart = lastTick = now;
				sfx::Mixer::get().setRoll( this, 0.f, 14.f );
				if( soundOn() ) sfx::Mixer::get().play( sfx::Bank::get().fanfare, 0.8f );
				if( winner >= 0 && winner < (int)entries.size() )
				{
					winners.push_back( { entries[ winner ].name, entries[ winner ].photo } );
					if( winners.size() > 500 ) winners.erase( winners.begin() );
					listDirty = true;
				}
			}
		}
	}

	// ---- default folder Documents/LuckySpin ----
	std::string defaultTxt() const { return homeDir.empty() ? std::string() : homeDir + PATH_SEP + "participants.txt"; }
	std::string defaultPhotos() const { return homeDir.empty() ? std::string() : homeDir + PATH_SEP + "Photos"; }
	void ensureLuckyDir()
	{
		if( homeDir.empty() ) return;
		makeDir( dirName( homeDir ) );
		makeDir( homeDir );
		makeDir( defaultPhotos() );
		if( fileMTime( defaultTxt() ) < 0 )
		{
			std::string sample;
			for( char c : participantsText ) sample += ( c == ',' ) ? '\n' : c;
			std::string clean;
			for( size_t i = 0; i < sample.size(); i++ ) if( !( sample[ i ] == ' ' && ( i == 0 || sample[ i - 1 ] == '\n' ) ) ) clean += sample[ i ];
			writeFileUtf8Path( defaultTxt(), clean + "\n" );
		}
		defaultTxtTime = fileMTime( defaultTxt() );
		useDefaultFile = defaultTxtTime >= 0;
	}
	std::string currentPhotoDir()
	{
		if( !photoPath.empty() )
		{
			for( auto& f : listDir( photoPath ) )
				if( isImageName( f ) ) return photoPath;
			return dirName( photoPath );
		}
		if( useFile && !txtPath.empty() ) return dirName( txtPath );
		return defaultPhotos();
	}
	std::string photoSig( const std::string& dir )
	{
		std::string sig;
		if( dir.empty() ) return sig;
		std::vector< std::string > v;
		for( auto& f : listDir( dir ) ) if( isImageName( f ) ) v.push_back( f );
		std::sort( v.begin(), v.end() );
		for( auto& f : v ) { sig += f; sig += '|'; }
		return sig;
	}
	// every second: pick up edits of participants.txt and new / removed photos
	void pollFiles( double now )
	{
		if( now - lastPoll < 1.0 ) return;
		lastPoll = now;
		long long t = fileMTime( defaultTxt() );
		if( t >= 0 && t != defaultTxtTime )
		{
			defaultTxtTime = t;
			useDefaultFile = true;
			useFile        = false;
			participantsChanged = true;
		}
		if( useFile && !txtPath.empty() )
		{
			long long t2 = fileMTime( txtPath );
			if( t2 != txtTime ) { txtTime = t2; participantsChanged = true; }
		}
		std::string sig = photoSig( currentPhotoDir() );
		if( sig != photoSignature ) participantsChanged = true;
	}
	long long txtTime = -2;

	// ---- participants ----

	void rebuild()
	{
		entries.clear();
		// photo folder: explicit photo param, else the TXT file's folder
		std::string photoDir = currentPhotoDir();
		photoSignature       = photoSig( photoDir );
		std::vector< std::string > photoFiles;
		if( !photoDir.empty() )
		{
			for( auto& f : listDir( photoDir ) )
				if( isImageName( f ) ) photoFiles.push_back( f );
			std::sort( photoFiles.begin(), photoFiles.end() );
		}
#ifdef _WIN32
		const char sep = '\\';
#else
		const char sep = '/';
#endif
		auto stem = []( const std::string& f ) { size_t k = f.find_last_of( '.' ); return f.substr( 0, k ); };

		if( vals[ P_SOURCE ] > 0.5f )
		{
			// every photo is a participant; its name comes from the file name
			for( auto& f : photoFiles )
			{
				std::string n = stem( f );
				for( auto& c : n ) if( c == '_' ) c = ' ';
				Entry e;
				e.name  = utf8Decode( n );
				e.photo = photoDir + sep + f;
				entries.push_back( std::move( e ) );
			}
		}
		else
		{
			std::string text = participantsText;
			if( useFile && !txtPath.empty() )
			{
				if( !readFileUtf8Path( txtPath, text ) ) text.clear();
				txtTime = fileMTime( txtPath );
			}
			else if( useDefaultFile )
			{
				if( !readFileUtf8Path( defaultTxt(), text ) ) text = participantsText;
			}
			if( text.size() >= 3 && (unsigned char)text[ 0 ] == 0xEF && (unsigned char)text[ 1 ] == 0xBB && (unsigned char)text[ 2 ] == 0xBF )
				text.erase( 0, 3 );
			std::map< U32, std::string > byKey;
			for( auto& f : photoFiles ) byKey[ keyOf( utf8Decode( stem( f ) ) ) ] = f;
			std::string src = ( useFile && !txtPath.empty() ) ? txtPath : std::string();
			bool csv = src.size() > 4 && lowerAscii( src.substr( src.size() - 4 ) ) == ".csv";
			for( auto& n : parseNameList( text, csv ) )
			{
				Entry en;
				en.name = utf8Decode( n );
				auto it = byKey.find( keyOf( en.name ) );
				if( it != byKey.end() ) en.photo = photoDir + sep + it->second;
				entries.push_back( std::move( en ) );
			}
		}

		{
			// fewer pixels per picture when there are many of them (500 x 256 px = ~130 MB)
			std::vector< std::string > all;
			std::set< std::string > keep;
			for( auto& e : entries ) if( !e.photo.empty() ) { all.push_back( e.photo ); keep.insert( e.photo ); }
			for( auto& w : winners ) if( !w.photo.empty() ) keep.insert( w.photo );
			int side = all.size() <= 60 ? 640 : all.size() <= 150 ? 400 : 256;
			photos.keepOnly( keep, side );
			photos.prefetch( all, false );
		}
		winner              = -1;
		angle               = 0;
		spinning            = false;
		shuffleSeq.clear();
		shuffleIdx          = -1;
		overlayDirty = wheelDirty = cardDirty = true;
		participantsChanged = false;
	}

	void startSpin( double now )
	{
		freshView = false;
		lastTickSector = INT32_MIN;
		if( vals[ P_REMOVEWINNER ] > 0.5f && winner >= 0 && winner < (int)entries.size() )
		{
			entries.erase( entries.begin() + winner );
			winner     = -1;
			wheelDirty = overlayDirty = cardDirty = true;
		}
		if( entries.empty() ) return;
		int n  = (int)entries.size();
		winner = std::uniform_int_distribution< int >( 0, n - 1 )( rng );
		double target  = wrap2pi( -( winner + 0.5 ) * 2 * M_PI / n );
		spinStartAngle = wrap2pi( angle );
		spinDelta      = (int)vals[ P_TURNS ] * 2 * M_PI + wrap2pi( target - spinStartAngle );
		spinDuration   = vals[ P_DURATION ];
		spinStartTime  = now;
		spinning       = true;
		overlayDirty = cardDirty = true;

		// randomizer: names change fast, then slower; the LAST change is the winner, shown a moment before
		// the end so the result never jumps to another name. Intervals grow smoothly up to ~0.5 s.
		const double hold = std::min( 0.9, spinDuration * 0.12 );
		const double span = spinDuration - hold;
		const double i0 = 0.12 - vals[ P_TURNS ] * 0.006, i1 = 0.5;
		int T = 6;
		auto intervalSum = [&]( int n ) {
			double sum = 0;
			for( int k = 0; k < n - 1; k++ ) sum += i0 + ( i1 - i0 ) * std::pow( k / std::max( 1.0, n - 2.0 ), 2.0 );
			return sum;
		};
		while( T < 400 && intervalSum( T + 1 ) <= span ) T++;
		const double scaleT = span / std::max( 1e-6, intervalSum( T ) );
		shuffleTimes.assign( T, 0.0 );
		for( int k = 1; k < T; k++ )
			shuffleTimes[ k ] = shuffleTimes[ k - 1 ] + ( i0 + ( i1 - i0 ) * std::pow( ( k - 1 ) / std::max( 1.0, T - 2.0 ), 2.0 ) ) * scaleT;
		shuffleSeq.assign( T, winner );
		std::uniform_int_distribution< int > d( 0, n - 1 );
		for( int i = T - 2; i >= 0; i-- )
		{
			int v = d( rng );
			if( n > 1 ) while( v == shuffleSeq[ i + 1 ] ) v = d( rng );
			shuffleSeq[ i ] = v;
		}
		shuffleIdx = -1;
		// the pictures this draw will show: winner first, then the names in the order they flash by
		std::vector< std::string > need;
		need.push_back( entries[ winner ].photo );
		for( int v : shuffleSeq ) need.push_back( entries[ v ].photo );
		photos.prefetch( need, true );
	}

	uint32_t hueShift( uint32_t c ) const
	{
		int r = ( c >> 16 ) & 255, g = ( c >> 8 ) & 255, b = c & 255;
		float hue = vals[ P_HUE ];
		if( hue > 0.001f )
		{
			double a = hue * 2 * M_PI, C = std::cos( a ), S = std::sin( a ), k = std::sqrt( 3.0 );
			double avg = ( r + g + b ) / 3.0;
			double nr  = avg + ( r - avg ) * C + ( g - b ) * S / k;
			double ng  = avg + ( g - avg ) * C + ( b - r ) * S / k;
			double nb  = avg + ( b - avg ) * C + ( r - g ) * S / k;
			auto cl    = []( double v ) { return (int)std::clamp( v, 0.0, 255.0 ); };
			r = cl( nr ); g = cl( ng ); b = cl( nb );
		}
		return 0xff000000u | ( r << 16 ) | ( g << 8 ) | b;
	}
	uint32_t sectorColor( int i ) const
	{
		int pal = std::clamp( (int)std::lround( vals[ P_PALETTE ] ), 0, 3 );
		int idx = i % 8;
		if( i > 0 && i + 1 == (int)entries.size() && idx == 0 ) idx = 2;
		return hueShift( PALETTES[ pal ][ idx ] );
	}
	void rayColors( float* a, float* b ) const
	{
		int pal = std::clamp( (int)std::lround( vals[ P_PALETTE ] ), 0, 3 );
		uint32_t ca = hueShift( RAYS[ pal ][ 0 ] ), cb = hueShift( RAYS[ pal ][ 1 ] );
		for( int i = 0; i < 3; i++ )
		{
			a[ i ] = ( ( ca >> ( 16 - 8 * i ) ) & 255 ) / 255.f;
			b[ i ] = ( ( cb >> ( 16 - 8 * i ) ) & 255 ) / 255.f;
		}
	}

	// ---- positions of things the emoji sit next to (filled by the draw functions) ----
	struct Anchors
	{
		// randomizer card, in card pixels (0..1024)
		bool cardIdle = false, cardShuffle = false, cardResult = false, cardLabel = false, cardPhoto = false;
		float labelX0 = 0, labelX1 = 0, labelY = 0, photoX = 0, photoY = 0, photoD = 0, faceX = 0, faceY = 0, faceD = 0;
		// wheel overlay, in overlay pixels (0..1536)
		bool banner = false, hubFace = false;
		float bannerY = 0, hubD = 0;
		// winners list, in list pixels (0..1024)
		float titleHalf = 0;
	} anc;

	static float popIn( double t )// 0 -> 1 with a small overshoot
	{
		if( t <= 0 ) return 0.f;
		if( t >= 0.45 ) return 1.f;
		double x = t / 0.45, c1 = 1.70158, c3 = c1 + 1;
		return (float)( 1 + c3 * std::pow( x - 1, 3 ) + c1 * std::pow( x - 1, 2 ) );
	}

	// emoji sprites for this frame: A = (x, y, size, alpha) in shader p-space, B = (u0, v0, mirror, layer)
	int buildSprites( double now, float* A, float* B, float* C )
	{
		if( !emojiOn() ) return 0;
		int n = 0;
		const float cs = sizeFactor() * 0.78f;
		auto add = [&]( int emo, float px, float py, float size, double t, bool mirror, int layer, float alpha = 1.f, float rot = 0.f, float shine = -9.f ) {
			if( n >= 8 || size <= 0 ) return;
			const EmojiSheet& es = EMOJI_SHEETS[ emo ];
			double ph = std::fmod( std::max( 0.0, t ), (double)es.loop ) / es.loop;
			int fr = std::min( es.frames - 1, (int)( ph * es.frames ) );
			int cell = es.cell, perRow = 768 / cell;
			A[ n * 4 + 0 ] = px; A[ n * 4 + 1 ] = py; A[ n * 4 + 2 ] = size; A[ n * 4 + 3 ] = alpha;
			B[ n * 4 + 0 ] = ( ( emo % 4 ) * 768 + ( fr % perRow ) * cell ) / (float)ATLAS_W;
			B[ n * 4 + 1 ] = ( ( emo / 4 ) * 768 + ( fr / perRow ) * cell ) / (float)ATLAS_H;
			B[ n * 4 + 2 ] = mirror ? 1.f : 0.f;
			B[ n * 4 + 3 ] = (float)layer;
			C[ n * 4 + 0 ] = rot; C[ n * 4 + 1 ] = shine;
			C[ n * 4 + 2 ] = cell / (float)ATLAS_W; C[ n * 4 + 3 ] = cell / (float)ATLAS_H;
			n++;
		};
		// the 3D trophy, brought to life: floats, tilts and a highlight sweeps across it every few seconds
		auto trophy = [&]( float px, float py, float size, int layer, float alpha = 1.f ) {
			double tt = now - t0;
			float bob = (float)std::sin( tt * 2.1 ) * size * 0.035f;
			float rot = (float)std::sin( tt * 1.3 ) * 0.07f;
			float sw = (float)std::fmod( tt, 3.2 ) / 1.1f;// sweep 0..1 during the first 1.1 s of every 3.2 s
			add( EMO_TROPHY, px, py + bob, size * ( 1.f + 0.02f * (float)std::sin( tt * 4.2 ) ), 0, false, layer, alpha, rot, sw <= 1.f ? -0.3f + sw * 1.9f : -9.f );
		};
		auto card = [&]( float x, float y, float d ) { return std::array< float, 3 >{ ( x / CARD - 0.5f ) * cs, ( y / CARD - 0.5f ) * cs, d / CARD * cs }; };
		auto ovl  = [&]( float x, float y, float d ) { return std::array< float, 3 >{ x / TEX - 0.5f, y / TEX - 0.5f, d / TEX }; };
		const double since = now - celebrateStart;
		const float pop = popIn( since );
		if( randomizer() )
		{
			if( anc.cardIdle )
			{
				auto c = card( 512, 360, 430 );
				trophy( c[ 0 ], c[ 1 ], c[ 2 ], 0 );
			}
			if( anc.cardShuffle )
			{
				auto c = card( 512, 92, 150 );
				add( EMO_CROSSED_FINGERS, c[ 0 ], c[ 1 ], c[ 2 ], now - spinStartTime, false, 0 );
			}
			if( anc.cardResult )
			{
				if( anc.cardLabel )
				{
					auto l = card( anc.labelX0 - 68, anc.labelY, 150 );
					auto r = card( anc.labelX1 + 68, anc.labelY, 150 );
					add( EMO_POPPER, l[ 0 ], l[ 1 ], l[ 2 ] * pop, since, true, 0 );
					add( EMO_POPPER, r[ 0 ], r[ 1 ], r[ 2 ] * pop, since, false, 0 );
				}
				auto f = card( anc.faceX, anc.faceY, anc.faceD );
				trophy( f[ 0 ], f[ 1 ], f[ 2 ] * popIn( since - 0.15 ), 0 );
			}
		}
		else
		{
			if( anc.banner )
			{
				auto l = ovl( 409.242f - 52, anc.bannerY + 19, 110 );
				auto r = ovl( 1126.76f + 52, anc.bannerY + 19, 110 );
				add( EMO_POPPER, l[ 0 ], l[ 1 ], l[ 2 ] * pop, since, true, 0 );
				add( EMO_POPPER, r[ 0 ], r[ 1 ], r[ 2 ] * pop, since, false, 0 );
			}
			if( anc.hubFace )
			{
				auto h = ovl( 768, 768, anc.hubD );
				trophy( h[ 0 ], h[ 1 ], h[ 2 ] * popIn( since - 0.15 ), 0 );
			}
		}
		// winners list title: two DIFFERENT victory emoji that change every few seconds
		if( listAlphaAt( now ) > 0.f )
		{
			static const int pool[] = { EMO_POPPER, EMO_PARTY_FACE, EMO_STAR_STRUCK, EMO_GLOWING_STAR, EMO_CLAPPING,
			                            EMO_HUNDRED, EMO_RAISING_HANDS, EMO_SUNGLASSES, EMO_THUMBS_UP, EMO_TROPHY };
			const int P = (int)( sizeof pool / sizeof pool[ 0 ] );
			const double slotLen = 3.4, tt = now - t0;
			const long slot = (long)std::floor( tt / slotLen );
			const double inSlot = tt - slot * slotLen;
			auto pick = [&]( long sl, int k ) {
				unsigned h = (unsigned)( sl * 2654435761u ) ^ ( (unsigned)k * 40503u + 0x9e37u );
				h ^= h >> 13; h *= 0x5bd1e995u; h ^= h >> 15;
				return (int)( h % (unsigned)P );
			};
			int a = pick( slot, 1 ), b = pick( slot, 2 );
			if( b == a ) b = ( a + 1 + (int)( pick( slot, 3 ) % ( P - 1 ) ) ) % P;
			float k = popIn( inSlot ) * ( inSlot > slotLen - 0.25 ? (float)( ( slotLen - inSlot ) / 0.25 ) : 1.f );
			auto l = card( 512 - anc.titleHalf - 66, 112, 124 );
			auto r = card( 512 + anc.titleHalf + 66, 112, 124 );
			if( pool[ a ] == EMO_TROPHY ) trophy( l[ 0 ], l[ 1 ], l[ 2 ] * k, 1 );
			else add( pool[ a ], l[ 0 ], l[ 1 ], l[ 2 ] * k, inSlot, false, 1 );
			if( pool[ b ] == EMO_TROPHY ) trophy( r[ 0 ], r[ 1 ], r[ 2 ] * k, 1 );
			else add( pool[ b ], r[ 0 ], r[ 1 ], r[ 2 ] * k, inSlot + 0.4, false, 1 );
		}
		return n;
	}

	// radius of the clean disc in the middle of a wheel with many sectors (where the wedges get thinner than ~3 px)
	static float bigDiscRadius( int n, float rad, float s )
	{
		return std::min( rad * 0.45f, std::max( s * 65.f, n * 3.2f / ( 2.f * (float)M_PI ) ) );
	}
	// ---- wheel drawing (geometry identical to the original) ----
	void drawWheel()
	{
		canvas.clear();
		const float s = sizeFactor(), rad = s * 599.04f, C = 768.f, tl = C - rad;
		canvas.fillCircle( tl - s * 12.f, tl - s * 12.f, 2 * rad + s * 24.f, GOLD );
		canvas.fillCircle( tl, tl, 2 * rad, DARK );
		const int n = (int)entries.size();
		if( n > 0 )
		{
			const float a = 360.f / n, base = std::min( a * 4.f, 56.f );
			// sector lines get thinner with the sectors and start where they stop crowding together;
			// with hundreds of names they would only paint the wheel white
			const float arcRim = 2.f * (float)M_PI * rad / n;
			float pen          = std::min( ( vals[ P_BORDER ] * 12.f + 1.f ) * s, arcRim * 0.2f );
			const bool lines   = pen >= 0.6f;
			const bool big     = n > 60;
			const float rLine  = big ? bigDiscRadius( n, rad, s ) : 0.f;
			// names only while they can be read: below ~12 px per sector they become dust
			const bool labels = n <= 12 || rad * 0.93f * ( 2.f * (float)M_PI / n ) >= 12.f;
			if( big ) canvas.fillSectors( C, C, rad, n, -90.f, [&]( int i ) { return sectorColor( i ); } );
			for( int i = 0; i < n; i++ )
			{
				float start = i * a - 90.f;
				if( !big ) canvas.fillPie( tl, tl, 2 * rad, start, a, sectorColor( i ) );
				double sr = start * M_PI / 180.0;
				if( lines )
					canvas.drawLine( (float)std::cos( sr ) * rLine + C, (float)std::sin( sr ) * rLine + C,
					                 (float)std::cos( sr ) * rad + C, (float)std::sin( sr ) * rad + C, pen, 0xbeffffff );
				if( !labels ) continue;
				float mid = start + a * 0.5f;
				double mr = mid * M_PI / 180.0;
				float cosA = (float)std::cos( mr ), sinA = (float)std::sin( mr );
				float ox = C + cosA * rad * 0.55f, oy = C + sinA * rad * 0.55f;
				if( std::cos( mr ) < 0 ) { cosA = -cosA; sinA = -sinA; }
				float fs = ( vals[ P_FONTSIZE ] + 0.5f ) * base * 0.598889f;
				if( n <= 12 )
					canvas.drawFitted( entries[ i ].name, fs, -rad * 0.38f, -fs * 0.8f, rad * 0.76f, fs * 1.6f, ox, oy, cosA, sinA );
				else
				{
					// many names: text sits against the rim and the size is chosen so that the inner end of
					// the text still fits in its (narrow) sector - neighbours never overlap
					Font& F         = Font::get();
					const float rOut = rad * 0.93f, rMin = s * 75.f;
					const double sectorRad = 2 * M_PI / n;
					float w = 0;
					for( ; fs > 8.f; fs -= 0.5f )
					{
						w = F.width( entries[ i ].name, fs ) + fs / 3.f;
						float rIn = std::max( rMin, rOut - w );
						if( rOut - rIn >= w - 0.5f && rIn * sectorRad >= fs * 1.22f ) break;
					}
					w = std::min( w, rOut - rMin );
					const float rc = rOut - w * 0.5f;
					const float cx = C + (float)std::cos( mr ) * rc, cy = C + (float)std::sin( mr ) * rc;
					canvas.drawText( entries[ i ].name, fs, -w * 0.5f - 2, -fs * 0.8f, w + 4, fs * 1.6f, cx, cy, cosA, sinA );
				}
			}
		}
		if( n > 60 )
		{
			// the middle of a wheel with hundreds of wedges is a grey blur: cover it with a clean disc
			float rd = bigDiscRadius( n, rad, s );
			if( rd > s * 70.f )
			{
				canvas.fillCircle( C - rd - s * 8.f, C - rd - s * 8.f, 2 * rd + s * 16.f, GOLD );
				canvas.fillCircle( C - rd, C - rd, 2 * rd, DARK );
			}
		}
		canvas.fillCircle( C - s * 65.f, C - s * 65.f, s * 130.f, GOLD );
		canvas.fillCircle( C - s * 49.f, C - s * 49.f, s * 98.f, DARK );
	}

	U32 winnerLabel( bool withColon ) const
	{
		if( english() ) return utf8Decode( withColon ? "WINNER: " : "WINNER" );
		return utf8Decode( withColon ? u8"ПЕРЕМОЖЕЦЬ: " : u8"ПЕРЕМОЖЕЦЬ" );
	}
	U32 addLabel() const { return utf8Decode( english() ? "ADD PARTICIPANTS" : u8"ДОДАЙТЕ УЧАСНИКІВ" ); }

	void drawOverlay()
	{
		canvas.clear();
		anc.banner = anc.hubFace = false;
		const float s = sizeFactor(), rad = s * 599.04f, C = 768.f, tl = C - rad, m = s * 38.f;
		float tri[ 6 ] = { C - m, tl - m, C + m, tl - m, C, tl + m };
		if( !spinning && !freshView && winner >= 0 && winner < (int)entries.size() && vals[ P_SHOWWINNER ] > 0.5f )
		{
			float y = vals[ P_WINNERPOS ] > 0.5f ? ( tl - m ) - 4.79111f - 38.3289f : rad + C + s * 12.f + 4.79111f;
			anc.banner  = true;
			anc.bannerY = y;
			auto wph = photoOf( entries[ winner ].photo );
			if( !wph ) { anc.hubFace = true; anc.hubD = std::max( s * 300.f, 150.f ); }
			canvas.fillRect( 409.242f, y, 717.517f, 38.3289f, DARK );
			U32 t = winnerLabel( true );
			t.insert( t.end(), entries[ winner ].name.begin(), entries[ winner ].name.end() );
			canvas.drawFitted( t, 31.1422f, 415.23f, y + 1.19778f, 705.539f, 35.9333f );
			// winner photo on the hub
			if( wph )
			{
				float d = std::max( s * 300.f, 120.f );
				canvas.fillCircle( C - d * 0.5f - s * 10, C - d * 0.5f - s * 10, d + s * 20, GOLD );
				canvas.drawPhotoCircle( *wph, C, C, d );
			}
		}
		else if( entries.empty() )
			canvas.drawFitted( addLabel(), 50.f, tl, 698.f, 2 * rad, 140.f );
		else
		{
			// title banner while waiting / spinning, in the same place as the winner banner
			U32 title = titleFor( true );
			if( !title.empty() )
			{
				float y = vals[ P_WINNERPOS ] > 0.5f ? ( tl - m ) - 4.79111f - 38.3289f : rad + C + s * 12.f + 4.79111f;
				canvas.fillRect( 409.242f, y, 717.517f, 38.3289f, DARK );
				canvas.drawFitted( title, 31.1422f, 415.23f, y + 1.19778f, 705.539f, 35.9333f, 0, 0, 1, 0, 0xfff6c445 );
			}
		}
		canvas.fillTriangle( tri, GOLD );
	}

	// Winners List: the wheel / card fades out and the list fades in. When the switch is on, the list
	// comes back by itself ~2.5 s after every draw (time to see the winner and the confetti).
	float listAlphaAt( double ) const
	{
		float t = std::clamp( listA, 0.f, 1.f );
		return t * t * ( 3 - 2 * t );
	}
	bool listTarget( double now ) const
	{
		return vals[ P_SHOWLIST ] > 0.5f && !spinning && !spinRequested && !freshView && now - celebrateStart >= 2.5;
	}

	// ---- winners list panel (1024 x 1024, shown over the wheel / card) ----
	void drawList()
	{
		list.clear();
		const float W = (float)CARD, cx = W * 0.5f;
		list.fillRect( 24, 24, W - 48, W - 48, 0xfa15161c, 56 );
		// title
		U32 title = utf8Decode( english() ? "WINNERS" : u8"ПЕРЕМОЖЦІ" );
		{
			float tw = std::min( 560.f, Font::get().width( title, 64.f ) + 20.f );
			anc.titleHalf = tw * 0.5f;
			list.drawFitted( title, 64.f, cx - tw * 0.5f - 10, 64, tw + 20, 100, 0, 0, 1, 0, 0xfff6c445 );
		}
		list.fillRect( 90, 186, W - 180, 4, 0x66f6c445, 2 );
		if( winners.empty() )
		{
			list.drawFitted( utf8Decode( english() ? "No winners yet" : u8"Переможців ще немає" ), 54.f, 60, 430, W - 120, 120, 0, 0, 1, 0, 0xccffffff );
			return;
		}
		// last 20 winners, numbered from the start of the session
		const size_t total = winners.size(), shown = std::min< size_t >( total, 20 ), first = total - shown;
		const int cols = shown > 10 ? 2 : 1;
		const int rows = cols == 1 ? (int)shown : 10;
		const float top = 214, bottom = W - 60, rowH = std::min( 96.f, ( bottom - top ) / rows );
		const float colW = ( W - 120 ) / cols, fs = rowH * 0.56f;
		bool anyPhoto = false;
		for( size_t k = 0; k < shown; k++ ) anyPhoto = anyPhoto || !winners[ first + k ].photo.empty();
		for( size_t k = 0; k < shown; k++ )
		{
			const Win& w = winners[ first + k ];
			int c = cols == 1 ? 0 : (int)( k / 10 ), r = cols == 1 ? (int)k : (int)( k % 10 );
			float x = 60 + c * colW, y = top + r * rowH;
			bool last = first + k == total - 1;
			if( last ) list.fillRect( x - 8, y + 3, colW - 4, rowH - 6, 0x40f6c445, ( rowH - 6 ) * 0.5f );
			float d = rowH * 0.78f;
			list.fillCircle( x, y + ( rowH - d ) * 0.5f, d, last ? 0xfff6c445 : 0xff3a3d4f );
			char num[ 8 ];
			snprintf( num, sizeof num, "%zu", first + k + 1 );
			list.drawFitted( utf8Decode( num ), d * 0.5f, x - 10, y, d + 20, rowH, 0, 0, 1, 0, last ? 0xff1b1c22 : 0xffffffff );
			float nx = x + d + 14;
			if( anyPhoto )
			{
				if( auto ph = photoOf( w.photo ) ) list.drawPhotoCircle( *ph, nx + d * 0.5f, y + rowH * 0.5f, d );
				else list.fillCircle( nx, y + ( rowH - d ) * 0.5f, d, 0xff2a2c38 );
				nx += d + 12;
			}
			float nw = x + colW - 16 - nx;
			// left-aligned name: measure and place a centered box of exactly the text width
			Font& F = Font::get();
			float size = fs;
			while( size > 12 && F.width( w.name, size ) + size / 3.f > nw ) size -= 1.f;
			float tw = std::min( nw, F.width( w.name, size ) + size / 3.f + 6 );
			list.drawText( w.name, size, nx, y, tw, rowH, 0, 0, 1, 0, 0xffffffff );
		}
		if( total > shown )
		{
			char more[ 64 ];
			snprintf( more, sizeof more, english() ? "+%zu earlier" : "+%zu раніше", first );
			list.drawFitted( utf8Decode( more ), 28.f, W - 300, W - 70, 240, 40, 0, 0, 1, 0, 0x99ffffff );
		}
	}

	// ---- randomizer card (1024 x 1024, drawn over the rays) ----
	void drawCard()
	{
		card.clear();
		const float W = (float)CARD, cx = W * 0.5f;
		const float fsK = 0.6f + vals[ P_FONTSIZE ] * 0.8f;// Font Size param: 0.6x .. 1.4x
		const bool result = !spinning && !freshView && winner >= 0 && winner < (int)entries.size();
		const bool shuffling = spinning && shuffleIdx >= 0 && shuffleIdx < (int)shuffleSeq.size();

		anc.cardIdle = anc.cardShuffle = anc.cardResult = anc.cardLabel = anc.cardPhoto = false;
		const bool emo = emojiOn();
		auto historyLine = [&]() {
			if( winners.empty() ) return;
			std::vector< U32 > history;
			for( size_t i = 0; i < winners.size() && i < 5; i++ ) history.push_back( winners[ winners.size() - 1 - i ].name );
			U32 h = utf8Decode( english() ? "Recent: " : u8"Останні: " );
			for( size_t i = 0; i < history.size(); i++ )
			{
				if( i ) { h.push_back( ',' ); h.push_back( ' ' ); }
				h.insert( h.end(), history[ i ].begin(), history[ i ].end() );
			}
			card.fillRect( 60, 900, W - 120, 74, 0x55000000, 37 );
			card.drawFitted( h, 40.f, 80, 900, W - 160, 74 );
		};

		if( entries.empty() )
		{
			card.drawFittedShadow( addLabel(), 70.f * fsK, 60, 452, W - 120, 120 );
			return;
		}
		if( !result && !shuffling )
		{
			// idle: an animated emoji above the caption (or just the caption, centred)
			anc.cardIdle = emo;
			U32 title = titleFor( false );
			if( !title.empty() ) card.drawFittedShadow( title, 120.f * fsK, 40, emo ? 640.f : 420.f, W - 80, 170 );
			return;
		}
		const Entry& e = entries[ result ? winner : shuffleSeq[ shuffleIdx ] ];
		const bool label = result && vals[ P_SHOWWINNER ] > 0.5f;
		anc.cardShuffle = emo && !result;
		anc.cardResult  = emo && result;
		if( label )
		{
			U32 lb = winnerLabel( false );
			float lw = std::min( W - 400, Font::get().width( lb, 44 ) + 90 );
			anc.cardLabel = true;
			anc.labelX0 = cx - lw * 0.5f; anc.labelX1 = cx + lw * 0.5f; anc.labelY = 106;
			card.fillRect( cx - lw * 0.5f, 70, lw, 72, 0xfff6c445, 36 );
			card.drawFitted( lb, 44.f, cx - lw * 0.5f, 70, lw, 72, 0, 0, 1, 0, 0xff2b2f45 );
		}
		if( !e.photo.empty() )
		{
			float d = 430, py = label ? 420 : 390;
			card.fillCircle( cx - d * 0.5f - 14, py - d * 0.5f - 14, d + 28, 0xffffffff );
			if( auto ph = photoOf( e.photo ) ) card.drawPhotoCircle( *ph, cx, py, d );
			else card.fillCircle( cx - d * 0.5f, py - d * 0.5f, d, 0xffd9dbe3 );// still loading
			anc.faceX = cx + 205; anc.faceY = py + 150; anc.faceD = 200;
			card.drawFittedShadow( e.name, 110.f * fsK, 40, label ? 660 : 640, W - 80, 170 );
		}
		else
		{
			anc.faceX = cx; anc.faceY = 320; anc.faceD = 290;
			float y = ( result && emo ) ? 520 : 400;
			// a drawn number ("1-100" list) is shown big, like a lottery ball
			bool numeric = !e.name.empty() && e.name.size() <= 6;
			for( uint32_t c : e.name ) numeric = numeric && c >= '0' && c <= '9';
			if( numeric ) card.drawFittedShadow( e.name, 330.f * fsK, 30, y - 110, W - 60, 420 );
			else card.drawFittedShadow( e.name, 150.f * fsK, 30, y, W - 60, 230 );
		}

	}

	// ---- GL ----
	void upload( int which, const Canvas& c )
	{
		glBindTexture( GL_TEXTURE_2D, tex[ which ] );
		glPixelStorei( GL_UNPACK_ALIGNMENT, 4 );
		glPixelStorei( GL_UNPACK_ROW_LENGTH, 0 );
#ifdef FFGL16
		glTexParameteri( GL_TEXTURE_2D, GL_GENERATE_MIPMAP, GL_TRUE );
		glTexImage2D( GL_TEXTURE_2D, 0, GL_RGBA8, c.W, c.H, 0, GL_BGRA, GL_UNSIGNED_INT_8_8_8_8_REV, c.px.data() );
#else
		glTexImage2D( GL_TEXTURE_2D, 0, GL_RGBA8, c.W, c.H, 0, GL_BGRA, GL_UNSIGNED_INT_8_8_8_8_REV, c.px.data() );
		glGenerateMipmap( GL_TEXTURE_2D );
#endif
		glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR );
		glBindTexture( GL_TEXTURE_2D, 0 );
	}

	static GLuint compile( GLenum type, const char* src )
	{
		GLuint sh = glCreateShader( type );
		glShaderSource( sh, 1, &src, nullptr );
		glCompileShader( sh );
		GLint ok = 0;
		glGetShaderiv( sh, GL_COMPILE_STATUS, &ok );
		if( !ok )
		{
			char log[ 1024 ];
			glGetShaderInfoLog( sh, sizeof log, nullptr, log );
#ifndef FFGL16
			FFGLLog::LogToHost( log );
#endif
			glDeleteShader( sh );
			return 0;
		}
		return sh;
	}

	bool buildGL()
	{
		GLuint vs = compile( GL_VERTEX_SHADER, kVS ), fs = compile( GL_FRAGMENT_SHADER, kFS );
		if( !vs || !fs ) { if( vs ) glDeleteShader( vs ); if( fs ) glDeleteShader( fs ); return false; }
		prog = glCreateProgram();
		glAttachShader( prog, vs );
		glAttachShader( prog, fs );
		glBindAttribLocation( prog, 0, "vPosition" );
		glBindAttribLocation( prog, 1, "vUV" );
		glLinkProgram( prog );
		glDeleteShader( vs );
		glDeleteShader( fs );
		GLint ok = 0;
		glGetProgramiv( prog, GL_LINK_STATUS, &ok );
		if( !ok ) return false;
		uWheel     = glGetUniformLocation( prog, "wheelTex" );
		uOverlay   = glGetUniformLocation( prog, "overlayTex" );
		uCard      = glGetUniformLocation( prog, "cardTex" );
		uAspect    = glGetUniformLocation( prog, "aspect" );
		uPos       = glGetUniformLocation( prog, "pos" );
		uScale     = glGetUniformLocation( prog, "scale" );
		uAngle     = glGetUniformLocation( prog, "angle" );
		uBg        = glGetUniformLocation( prog, "bg" );
		uCelebrate = glGetUniformLocation( prog, "celebrate" );
		uElapsed   = glGetUniformLocation( prog, "elapsed" );
		uMode      = glGetUniformLocation( prog, "mode" );
		uCardSize  = glGetUniformLocation( prog, "cardSize" );
		uTime      = glGetUniformLocation( prog, "time" );
		uPulse     = glGetUniformLocation( prog, "pulse" );
		uRayA      = glGetUniformLocation( prog, "rayA" );
		uRayB      = glGetUniformLocation( prog, "rayB" );
		uList      = glGetUniformLocation( prog, "listTex" );
		uListAlpha = glGetUniformLocation( prog, "listAlpha" );
		uEmo       = glGetUniformLocation( prog, "emoTex" );
		uSprN      = glGetUniformLocation( prog, "sprN" );
		uSprA      = glGetUniformLocation( prog, "sprA" );
		uSprB      = glGetUniformLocation( prog, "sprB" );
		uSprC      = glGetUniformLocation( prog, "sprC" );

#ifndef FFGL16
		const float quad[] = { -1, -1, 0, 0, 1, -1, 1, 0, -1, 1, 0, 1, 1, 1, 1, 1 };
		glGenVertexArrays( 1, &vao );
		glBindVertexArray( vao );
		glGenBuffers( 1, &vbo );
		glBindBuffer( GL_ARRAY_BUFFER, vbo );
		glBufferData( GL_ARRAY_BUFFER, sizeof quad, quad, GL_STATIC_DRAW );
		glEnableVertexAttribArray( 0 );
		glVertexAttribPointer( 0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof( float ), (void*)0 );
		glEnableVertexAttribArray( 1 );
		glVertexAttribPointer( 1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof( float ), (void*)( 2 * sizeof( float ) ) );
		glBindVertexArray( 0 );
		glBindBuffer( GL_ARRAY_BUFFER, 0 );

#endif
		glGenTextures( 5, tex );
		for( int i = 0; i < 5; i++ )
		{
			glBindTexture( GL_TEXTURE_2D, tex[ i ] );
			glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR );
			glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE );
			glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE );
			// start with an empty texture so nothing undefined is sampled
			uint32_t zero = 0;
			glTexImage2D( GL_TEXTURE_2D, 0, GL_RGBA8, 1, 1, 0, GL_BGRA, GL_UNSIGNED_INT_8_8_8_8_REV, &zero );
			glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR );
		}
		// emoji atlas (no mipmaps: sprite cells sit next to each other)
		{
			std::vector< uint32_t > atlas;
			buildEmojiAtlas( atlas );
			glBindTexture( GL_TEXTURE_2D, tex[ 4 ] );
			glPixelStorei( GL_UNPACK_ALIGNMENT, 4 );
			glTexImage2D( GL_TEXTURE_2D, 0, GL_RGBA8, ATLAS_W, ATLAS_H, 0, GL_BGRA, GL_UNSIGNED_INT_8_8_8_8_REV, atlas.data() );
			glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR );
		}
		glBindTexture( GL_TEXTURE_2D, 0 );
		return true;
	}
};

#ifdef FFGL16
static FFResult __stdcall CreateWheelOfFortune( CFreeFrameGLPlugin** pp )
{
	*pp = new WheelOfFortune();
	return *pp ? FF_SUCCESS : FF_FAIL;
}
#endif
