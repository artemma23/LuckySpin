// Wheel of Fortune — FFGL source plugin (macOS / Windows rebuild of VJOstrovWheelOfFortune.dll)
// Mode "Wheel": behaviour, palettes, geometry and shader of the original plugin.
// Mode "Randomizer": a card with rotating rays where names (and photos) shuffle, slow down and land on the winner.
// Photos: pick any image in a folder -> all jpg/png in that folder are used (as participants, or matched to names).

#include <FFGLSDK.h>
#ifndef _WIN32
#include <OpenGL/gl3.h>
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
#include <random>
#include <string>
#include <vector>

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

#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#include "stb_truetype.h"
#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_STATIC
#define STBI_ONLY_JPEG
#define STBI_ONLY_PNG
#define STBI_NO_STDIO
#include "stb_image.h"

// ---------------------------------------------------------------------------------------------
// Plugin info
// ---------------------------------------------------------------------------------------------
class WheelOfFortune;
static CFFGLPluginInfo PluginInfo( PluginFactory< WheelOfFortune >, "VJWF", "Wheel of Fortune",
                                   2, 1, 0, 200, FF_SOURCE, "Random participant wheel / randomizer", "VJ Ostrov" );

// ---------------------------------------------------------------------------------------------
// Shaders. mode 0 = the original wheel shader; mode 1 = randomizer card with rays.
// ---------------------------------------------------------------------------------------------
static const char* kVS = R"(#version 410 core
layout(location=0) in vec4 vPosition;layout(location=1) in vec2 vUV;out vec2 uv;void main(){gl_Position=vPosition;uv=vUV;}
)";
static const char* kFS = R"(#version 410 core
in vec2 uv;out vec4 fragColor;
uniform sampler2D wheelTex,overlayTex,cardTex;
uniform vec2 aspect,pos;
uniform float scale,angle,bg,celebrate,elapsed;
uniform int mode;
uniform float cardSize,time,pulse;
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
 if(celebrate>0.5&&elapsed<4.){for(int i=0;i<48;i++){float f=float(i);vec2 k=vec2(fract(sin(f*12.9898+2.)*43758.5453),fract(sin(f*78.233+1.)*12345.67));vec2 d=uv-vec2(k.x+.02*sin(elapsed*3.+f),1.2-k.y*.7-elapsed*(.18+k.x*.2));if(abs(d.x)<.003&&abs(d.y)<.008){r=vec4(.5+.5*cos(f+vec3(0,2,4)),1);}}}
 r.a+=bg*(1.-r.a);fragColor=r;
}
)";

// ---------------------------------------------------------------------------------------------
// Constants
// ---------------------------------------------------------------------------------------------
static const int TEX  = 1536;// wheel / overlay textures (as the original)
static const int CARD = 1024;// randomizer card texture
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
	P_PARTICIPANTS = 0,
	P_TXTPATH,
	P_FONTSIZE,
	P_SPIN,
	P_RESET,
	P_SHOWWINNER,
	P_WINNERPOS,
	P_CONFETTI,
	P_REMOVEWINNER,
	P_DURATION,
	P_TURNS,
	P_WHEELSIZE,
	P_POSX,
	P_POSY,
	P_PALETTE,
	P_HUE,
	P_BORDER,
	P_BACKGROUND,
	P_LANGUAGE,
	P_MODE,
	P_SOURCE,
	P_PHOTOS,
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

static std::shared_ptr< Image > loadImage( const std::string& path )
{
	std::string raw;
	if( !readFileUtf8Path( path, raw ) ) return nullptr;
	int w, h, ch;
	unsigned char* p = stbi_load_from_memory( (const unsigned char*)raw.data(), (int)raw.size(), &w, &h, &ch, 4 );
	if( !p ) return nullptr;
	int orient = exifOrientation( (const unsigned char*)raw.data(), raw.size() );
	// box downscale
	const int MAXD = 640;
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
// Plugin
// ---------------------------------------------------------------------------------------------
struct Entry
{
	U32 name;
	std::shared_ptr< Image > photo;
};

class WheelOfFortune : public CFFGLPlugin
{
public:
	WheelOfFortune() : canvas( TEX ), card( CARD )
	{
		SetMinInputs( 0 );
		SetMaxInputs( 0 );

		vals[ P_FONTSIZE ] = 0.5f; vals[ P_SHOWWINNER ] = 1.f; vals[ P_WINNERPOS ] = 0.f; vals[ P_CONFETTI ] = 1.f;
		vals[ P_REMOVEWINNER ] = 0.f; vals[ P_DURATION ] = 7.f; vals[ P_TURNS ] = 6.f; vals[ P_WHEELSIZE ] = 0.72f;
		vals[ P_POSX ] = 0.5f; vals[ P_POSY ] = 0.5f; vals[ P_PALETTE ] = 0.f; vals[ P_HUE ] = 0.f;
		vals[ P_BORDER ] = 0.2f; vals[ P_BACKGROUND ] = 0.f; vals[ P_LANGUAGE ] = 0.f; vals[ P_MODE ] = 0.f; vals[ P_SOURCE ] = 0.f;
		participantsText = "Oleksandr, Mariia, Dmytro, Anna, Serhii, Olha, Andrii, Olena";

		SetParamInfo( P_PARTICIPANTS, "Participants", FF_TYPE_TEXT, participantsText.c_str() );
		SetFileParamInfo( P_TXTPATH, "TXT Path", { "txt" }, "" );
		SetParamInfo( P_FONTSIZE, "Font Size", FF_TYPE_STANDARD, 0.5f );
		SetParamInfo( P_SPIN, "Spin", FF_TYPE_EVENT, false );
		SetParamInfo( P_RESET, "Reset", FF_TYPE_EVENT, false );
		SetParamInfo( P_SHOWWINNER, "Show Winner", FF_TYPE_BOOLEAN, true );
		SetOptionParamInfo( P_WINNERPOS, "Winner Position", 2, 0.f );
		SetParamElementInfo( P_WINNERPOS, 0, "Bottom", 0.f );
		SetParamElementInfo( P_WINNERPOS, 1, "Top", 1.f );
		SetParamInfo( P_CONFETTI, "Confetti", FF_TYPE_BOOLEAN, true );
		SetParamInfo( P_REMOVEWINNER, "Remove Winner", FF_TYPE_BOOLEAN, false );
		SetParamInfo( P_DURATION, "Duration (s)", FF_TYPE_STANDARD, 7.f );
		SetParamRange( P_DURATION, 2.f, 20.f );
		SetParamInfo( P_TURNS, "Turns", FF_TYPE_INTEGER, 6.f );
		SetParamRange( P_TURNS, 2.f, 12.f );
		SetParamInfo( P_WHEELSIZE, "Wheel Size", FF_TYPE_STANDARD, 0.72f );
		SetParamInfo( P_POSX, "Position X", FF_TYPE_STANDARD, 0.5f );
		SetParamInfo( P_POSY, "Position Y", FF_TYPE_STANDARD, 0.5f );
		SetOptionParamInfo( P_PALETTE, "Palette", 4, 0.f );
		SetParamElementInfo( P_PALETTE, 0, "Classic", 0.f );
		SetParamElementInfo( P_PALETTE, 1, "Luxury", 1.f );
		SetParamElementInfo( P_PALETTE, 2, "Mono", 2.f );
		SetParamElementInfo( P_PALETTE, 3, "Bright", 3.f );
		SetParamInfo( P_HUE, "Hue Shift", FF_TYPE_STANDARD, 0.f );
		SetParamInfo( P_BORDER, "Sector Border", FF_TYPE_STANDARD, 0.2f );
		SetParamInfo( P_BACKGROUND, "Background", FF_TYPE_STANDARD, 0.f );
		SetOptionParamInfo( P_LANGUAGE, "Language", 2, 0.f );
		SetParamElementInfo( P_LANGUAGE, 0, "Ukrainian", 0.f );
		SetParamElementInfo( P_LANGUAGE, 1, "English", 1.f );
		SetOptionParamInfo( P_MODE, "Mode", 2, 0.f );
		SetParamElementInfo( P_MODE, 0, "Wheel", 0.f );
		SetParamElementInfo( P_MODE, 1, "Randomizer", 1.f );
		SetOptionParamInfo( P_SOURCE, "List Source", 2, 0.f );
		SetParamElementInfo( P_SOURCE, 0, "Names", 0.f );
		SetParamElementInfo( P_SOURCE, 1, "Photos", 1.f );
		SetFileParamInfo( P_PHOTOS, "Photo Folder", { "jpg", "jpeg", "png" }, "" );

		rng.seed( std::random_device{}() );
	}

	~WheelOfFortune() override {}

	FFResult InitGL( const FFGLViewportStruct* vp ) override
	{
		currentViewport = *vp;
		if( !buildGL() ) { DeInitGL(); return FF_FAIL; }
		wheelDirty = overlayDirty = cardDirty = true;
		return FF_SUCCESS;
	}

	FFResult DeInitGL() override
	{
		if( tex[ 0 ] || tex[ 1 ] || tex[ 2 ] ) glDeleteTextures( 3, tex );
		tex[ 0 ] = tex[ 1 ] = tex[ 2 ] = 0;
		if( vbo ) glDeleteBuffers( 1, &vbo );
		if( vao ) glDeleteVertexArrays( 1, &vao );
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

		float w = (float)currentViewport.width, h = (float)currentViewport.height;
		if( w <= 0 ) w = 1920;
		if( h <= 0 ) h = 1080;
		float m = std::max( std::min( w, h ), 1.f );
		const float s = sizeFactor();

		glUseProgram( prog );
		for( int i = 0; i < 3; i++ )
		{
			glActiveTexture( GL_TEXTURE0 + i );
			glBindTexture( GL_TEXTURE_2D, tex[ i ] );
		}
		glUniform1i( uWheel, 0 );
		glUniform1i( uOverlay, 1 );
		glUniform1i( uCard, 2 );
		glUniform2f( uAspect, w / m, h / m );
		glUniform2f( uPos, vals[ P_POSX ], vals[ P_POSY ] );
		glUniform1f( uScale, 1.8f );
		glUniform1f( uAngle, (float)angle );
		glUniform1f( uBg, vals[ P_BACKGROUND ] );
		glUniform1f( uCelebrate, ( !spinning && winner >= 0 ) ? vals[ P_CONFETTI ] : 0.f );
		glUniform1f( uElapsed, (float)( now - celebrateStart ) );
		glUniform1i( uMode, rnd ? 1 : 0 );
		glUniform1f( uCardSize, s * 0.78f );
		glUniform1f( uTime, (float)std::fmod( now - t0, 10000.0 ) );
		glUniform1f( uPulse, pulseAmount( now ) );
		float ra[ 3 ], rb[ 3 ];
		rayColors( ra, rb );
		glUniform3f( uRayA, ra[ 0 ], ra[ 1 ], ra[ 2 ] );
		glUniform3f( uRayB, rb[ 0 ], rb[ 1 ], rb[ 2 ] );

		glBindVertexArray( vao );
		glDrawArrays( GL_TRIANGLE_STRIP, 0, 4 );
		glBindVertexArray( 0 );

		for( int i = 2; i >= 0; i-- )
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
		if( index < 2 || index >= P_COUNT || index == P_PHOTOS ) return FF_FAIL;
		if( index == P_SPIN ) { if( value > 0.5f ) spinRequested = true; return FF_SUCCESS; }
		if( index == P_RESET ) { if( value > 0.5f ) resetRequested = true; return FF_SUCCESS; }
		if( std::isnan( value ) || std::isinf( value ) ) return FF_FAIL;
		switch( index )
		{
		case P_DURATION: vals[ index ] = std::round( std::clamp( value, 2.f, 20.f ) * 1000.f ) / 1000.f; break;
		case P_TURNS: vals[ index ] = std::round( std::clamp( value, 2.f, 12.f ) ); break;
		case P_WINNERPOS:
		case P_LANGUAGE:
		case P_MODE:
			vals[ index ] = std::round( std::clamp( value, 0.f, 1.f ) );
			overlayDirty = cardDirty = wheelDirty = true;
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
		if( index < 2 || index >= P_COUNT || index == P_PHOTOS ) return 0.f;
		if( index == P_SPIN || index == P_RESET ) return 0.f;
		return vals[ index ];
	}

	FFResult SetTextParameter( unsigned int index, const char* value ) override
	{
		std::lock_guard< std::mutex > lock( mtx );
		std::string v = value ? value : "";
		if( index == P_PARTICIPANTS )
		{
			if( v != participantsText || useFile ) { participantsText = v; useFile = false; participantsChanged = true; }
			return FF_SUCCESS;
		}
		if( index == P_TXTPATH )
		{
			bool nf = !v.empty();
			if( v != txtPath || nf != useFile ) { txtPath = v; useFile = nf; participantsChanged = true; }
			return FF_SUCCESS;
		}
		if( index == P_PHOTOS )
		{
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
		if( index == P_PARTICIPANTS || index == P_TXTPATH || index == P_PHOTOS ) return GetTextParameter( index );
		static thread_local char d[ 32 ];
		float v = GetFloatParameter( index );
		if( index == P_LANGUAGE ) return const_cast< char* >( v > 0.5f ? "English" : "Ukrainian" );
		if( index == P_MODE ) return const_cast< char* >( v > 0.5f ? "Randomizer" : "Wheel" );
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
	double tAngle() const { return angle; } int tWinner() const { return winner; } bool tSpinning() const { return spinning; }
	size_t tCount() const { return entries.size(); } float tPulse( double now ) const { return pulseAmount( now ); }
	float tCardSize() const { return sizeFactor() * 0.78f; }
	void tRays( float* a, float* b ) const { rayColors( a, b ); }
#endif

private:
	// ---- state ----
	std::mutex mtx;
	float vals[ P_COUNT ] = {};
	std::string participantsText, txtPath, photoPath;
	bool useFile = false;
	std::vector< Entry > entries;
	std::vector< U32 > history;
	std::map< std::string, std::shared_ptr< Image > > photoCache;
	int winner = -1;
	double angle = 0, spinStartAngle = 0, spinDelta = 0, spinDuration = 7, spinStartTime = 0, celebrateStart = -1e9;
	double t0 = nowSec(), lastTick = -1e9;
	bool spinning = false, spinRequested = false, resetRequested = false, participantsChanged = true;
	bool wheelDirty = true, overlayDirty = true, cardDirty = true;
	std::vector< int > shuffleSeq;
	int shuffleIdx = -1;
	std::mt19937 rng;
	Canvas canvas, card;

	GLuint prog = 0, vao = 0, vbo = 0, tex[ 3 ] = { 0, 0, 0 };
	GLint uWheel = -1, uOverlay = -1, uCard = -1, uAspect = -1, uPos = -1, uScale = -1, uAngle = -1, uBg = -1, uCelebrate = -1, uElapsed = -1;
	GLint uMode = -1, uCardSize = -1, uTime = -1, uPulse = -1, uRayA = -1, uRayB = -1;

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
	bool randomizer() const { return vals[ P_MODE ] > 0.5f; }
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
		if( resetRequested )
		{
			history.clear();
			rebuild();
			spinRequested = resetRequested = false;
		}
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
			if( !shuffleSeq.empty() )
			{
				int k = std::min( (int)shuffleSeq.size() - 1, (int)std::floor( e * ( shuffleSeq.size() - 1 ) + 1e-6 ) );
				if( k != shuffleIdx ) { shuffleIdx = k; cardDirty = true; lastTick = now; }
			}
			if( t >= 1.0 )
			{
				angle    = wrap2pi( angle );
				spinning = false;
				overlayDirty = cardDirty = true;
				celebrateStart = lastTick = now;
				if( winner >= 0 && winner < (int)entries.size() )
				{
					history.insert( history.begin(), entries[ winner ].name );
					if( history.size() > 5 ) history.resize( 5 );
				}
			}
		}
	}

	// ---- participants ----
	std::shared_ptr< Image > cachedPhoto( const std::string& path )
	{
		auto it = photoCache.find( path );
		if( it != photoCache.end() ) return it->second;
		auto img           = loadImage( path );
		photoCache[ path ] = img;
		return img;
	}

	void rebuild()
	{
		entries.clear();
		// photo folder: explicit photo param, else the TXT file's folder
		std::string photoDir;
		if( !photoPath.empty() ) photoDir = dirName( photoPath );
		else if( useFile && !txtPath.empty() ) photoDir = dirName( txtPath );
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
				e.photo = cachedPhoto( photoDir + sep + f );
				entries.push_back( std::move( e ) );
			}
		}
		else
		{
			std::string text = participantsText;
			if( useFile && !txtPath.empty() )
				if( !readFileUtf8Path( txtPath, text ) ) text.clear();
			if( text.size() >= 3 && (unsigned char)text[ 0 ] == 0xEF && (unsigned char)text[ 1 ] == 0xBB && (unsigned char)text[ 2 ] == 0xBF )
				text.erase( 0, 3 );
			std::map< U32, std::string > byKey;
			for( auto& f : photoFiles ) byKey[ keyOf( utf8Decode( stem( f ) ) ) ] = f;
			std::string cur;
			auto flush = [&]() {
				const char* ws = " \t\r\n\v\f";
				size_t b = cur.find_first_not_of( ws ), e = cur.find_last_not_of( ws );
				if( b != std::string::npos )
				{
					Entry en;
					en.name = utf8Decode( cur.substr( b, e - b + 1 ) );
					auto it = byKey.find( keyOf( en.name ) );
					if( it != byKey.end() ) en.photo = cachedPhoto( photoDir + sep + it->second );
					entries.push_back( std::move( en ) );
				}
				cur.clear();
			};
			for( char c : text )
			{
				if( c == ',' || c == ';' || c == '\n' ) flush();
				else cur.push_back( c );
			}
			flush();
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

		// randomizer: sequence of shown names, ending on the winner, never the same twice in a row
		int T = std::max( 12, (int)vals[ P_TURNS ] * 8 );
		shuffleSeq.assign( T, winner );
		std::uniform_int_distribution< int > d( 0, n - 1 );
		for( int i = T - 2; i >= 0; i-- )
		{
			int v = d( rng );
			if( n > 1 ) while( v == shuffleSeq[ i + 1 ] ) v = d( rng );
			shuffleSeq[ i ] = v;
		}
		shuffleIdx = -1;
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
			const float a = 360.f / n, base = std::min( a * 4.f, 56.f ), pen = ( vals[ P_BORDER ] * 12.f + 1.f ) * s;
			for( int i = 0; i < n; i++ )
			{
				float start = i * a - 90.f;
				canvas.fillPie( tl, tl, 2 * rad, start, a, sectorColor( i ) );
				double sr = start * M_PI / 180.0;
				canvas.drawLine( C, C, (float)std::cos( sr ) * rad + C, (float)std::sin( sr ) * rad + C, pen, 0xbeffffff );
				float mid = start + a * 0.5f;
				double mr = mid * M_PI / 180.0;
				float cosA = (float)std::cos( mr ), sinA = (float)std::sin( mr );
				float ox = C + cosA * rad * 0.55f, oy = C + sinA * rad * 0.55f;
				if( std::cos( mr ) < 0 ) { cosA = -cosA; sinA = -sinA; }
				float fs = ( vals[ P_FONTSIZE ] + 0.5f ) * base * 0.598889f;
				canvas.drawFitted( entries[ i ].name, fs, -rad * 0.38f, -fs * 0.8f, rad * 0.76f, fs * 1.6f, ox, oy, cosA, sinA );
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
		const float s = sizeFactor(), rad = s * 599.04f, C = 768.f, tl = C - rad, m = s * 38.f;
		float tri[ 6 ] = { C - m, tl - m, C + m, tl - m, C, tl + m };
		if( !spinning && winner >= 0 && winner < (int)entries.size() && vals[ P_SHOWWINNER ] > 0.5f )
		{
			float y = vals[ P_WINNERPOS ] > 0.5f ? ( tl - m ) - 4.79111f - 38.3289f : rad + C + s * 12.f + 4.79111f;
			canvas.fillRect( 409.242f, y, 717.517f, 38.3289f, DARK );
			U32 t = winnerLabel( true );
			t.insert( t.end(), entries[ winner ].name.begin(), entries[ winner ].name.end() );
			canvas.drawFitted( t, 31.1422f, 415.23f, y + 1.19778f, 705.539f, 35.9333f );
			// winner photo on the hub
			if( entries[ winner ].photo )
			{
				float d = std::max( s * 300.f, 120.f );
				canvas.fillCircle( C - d * 0.5f - s * 10, C - d * 0.5f - s * 10, d + s * 20, GOLD );
				canvas.drawPhotoCircle( *entries[ winner ].photo, C, C, d );
			}
		}
		else if( entries.empty() )
			canvas.drawFitted( addLabel(), 50.f, tl, 698.f, 2 * rad, 140.f );
		canvas.fillTriangle( tri, GOLD );
	}

	// ---- randomizer card (1024 x 1024, drawn over the rays) ----
	void drawCard()
	{
		card.clear();
		const float W = (float)CARD, cx = W * 0.5f;
		const float fsK = 0.6f + vals[ P_FONTSIZE ] * 0.8f;// Font Size param: 0.6x .. 1.4x
		const bool result = !spinning && winner >= 0 && winner < (int)entries.size();
		const bool shuffling = spinning && shuffleIdx >= 0 && shuffleIdx < (int)shuffleSeq.size();

		auto historyLine = [&]() {
			if( history.empty() ) return;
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
			card.drawTrophy( cx, 400, 1.35f );
			card.drawFittedShadow( addLabel(), 70.f * fsK, 60, 700, W - 120, 120 );
			return;
		}
		if( !result && !shuffling )
		{
			// idle
			card.drawTrophy( cx, 360, 1.55f );
			if( english() ) card.drawFittedShadow( utf8Decode( "RANDOM PICK" ), 96.f * fsK, 50, 700, W - 100, 150 );
			else
			{
				card.drawFittedShadow( utf8Decode( u8"ГЕНЕРАЦІЯ" ), 84.f * fsK, 50, 655, W - 100, 115 );
				card.drawFittedShadow( utf8Decode( u8"ВИПАДКОВОГО ЗНАЧЕННЯ" ), 64.f * fsK, 50, 765, W - 100, 100 );
			}
			historyLine();
			return;
		}
		const Entry& e = entries[ result ? winner : shuffleSeq[ shuffleIdx ] ];
		const bool label = result && vals[ P_SHOWWINNER ] > 0.5f;
		if( label )
		{
			U32 lb = winnerLabel( false );
			float lw = std::min( W - 200, Font::get().width( lb, 44 ) + 90 );
			card.fillRect( cx - lw * 0.5f, 70, lw, 72, 0xfff6c445, 36 );
			card.drawFitted( lb, 44.f, cx - lw * 0.5f, 70, lw, 72, 0, 0, 1, 0, 0xff2b2f45 );
		}
		if( e.photo )
		{
			float d = 430, py = label ? 420 : 390;
			card.fillCircle( cx - d * 0.5f - 14, py - d * 0.5f - 14, d + 28, 0xffffffff );
			card.drawPhotoCircle( *e.photo, cx, py, d );
			if( result ) card.drawTrophy( cx + 230, py + 150, 0.55f );
			card.drawFittedShadow( e.name, 110.f * fsK, 40, label ? 660 : 640, W - 80, 170 );
		}
		else
		{
			if( result ) card.drawTrophy( cx, 330, 0.95f );
			float y = result ? 520 : 400;
			card.drawFittedShadow( e.name, 150.f * fsK, 30, y, W - 60, 230 );
		}
		if( result ) historyLine();
	}

	// ---- GL ----
	void upload( int which, const Canvas& c )
	{
		glBindTexture( GL_TEXTURE_2D, tex[ which ] );
		glPixelStorei( GL_UNPACK_ALIGNMENT, 4 );
		glPixelStorei( GL_UNPACK_ROW_LENGTH, 0 );
		glTexImage2D( GL_TEXTURE_2D, 0, GL_RGBA8, c.W, c.H, 0, GL_BGRA, GL_UNSIGNED_INT_8_8_8_8_REV, c.px.data() );
		glGenerateMipmap( GL_TEXTURE_2D );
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
			FFGLLog::LogToHost( log );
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

		glGenTextures( 3, tex );
		for( int i = 0; i < 3; i++ )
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
		glBindTexture( GL_TEXTURE_2D, 0 );
		return true;
	}
};
