// LuckySpin sound effects: synthesized in code (no sample files), mixed in software and played
// straight to the system output (macOS: AudioQueue from AudioToolbox, loaded at runtime;
// Windows: waveOut from winmm.dll, loaded at runtime). FFGL has no audio path of its own.
#pragma once
#include <atomic>
#include <chrono>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <memory>
#include <mutex>
#include <random>
#include <thread>
#include <vector>
#ifndef _WIN32
#include <dlfcn.h>
#endif

namespace sfx
{
static const int RATE = 44100;
typedef std::vector< float > Buf;

// ------------------------------------------------------------------------------------------
// synthesis
// ------------------------------------------------------------------------------------------
static float frand( uint32_t& s )
{
	s = s * 1664525u + 1013904223u;
	return ( ( s >> 8 ) & 0xFFFF ) / 32768.f - 1.f;
}
// wheel peg: a short woody click
static Buf makeTick()
{
	Buf b( (size_t)( RATE * 0.045 ) );
	uint32_t s = 7;
	float lp    = 0;
	for( size_t i = 0; i < b.size(); i++ )
	{
		float t = i / (float)RATE;
		float n = frand( s );
		lp += ( n - lp ) * 0.35f;
		float body = std::sin( 2 * (float)M_PI * 1750 * t ) * std::exp( -t * 160 ) * 0.55f;
		float knock = std::sin( 2 * (float)M_PI * 420 * t ) * std::exp( -t * 90 ) * 0.35f;
		b[ i ] = ( body + knock + ( n - lp ) * std::exp( -t * 500 ) * 0.5f ) * 0.8f;
	}
	return b;
}
// randomizer name change: a soft pluck "blip"
static Buf makeBlip()
{
	Buf b( (size_t)( RATE * 0.09 ) );
	float ph = 0;
	for( size_t i = 0; i < b.size(); i++ )
	{
		float t = i / (float)RATE;
		float f = 1320 - 500 * std::min( 1.f, t / 0.05f );
		ph += 2 * (float)M_PI * f / RATE;
		float env = std::min( 1.f, t / 0.003f ) * std::exp( -t * 38 );
		b[ i ] = ( std::sin( ph ) * 0.7f + std::sin( 2 * ph ) * 0.18f ) * env * 0.55f;
	}
	return b;
}
static void addBell( Buf& b, float start, float f, float amp, float decay )
{
	size_t s0 = (size_t)( start * RATE );
	for( size_t i = s0; i < b.size(); i++ )
	{
		float t   = ( i - s0 ) / (float)RATE;
		float env = std::min( 1.f, t / 0.004f ) * std::exp( -t * decay );
		if( env < 1e-4f && t > 0.1f ) break;
		float v = std::sin( 2 * (float)M_PI * f * t ) + 0.45f * std::sin( 2 * (float)M_PI * f * 2.005f * t ) * std::exp( -t * 2 ) +
		          0.22f * std::sin( 2 * (float)M_PI * f * 3.01f * t ) * std::exp( -t * 4 ) + 0.1f * std::sin( 2 * (float)M_PI * f * 4.2f * t ) * std::exp( -t * 7 );
		b[ i ] += v * env * amp;
	}
}
// win: cymbal + brass-like chord stab + bell arpeggio + sparkles
static Buf makeFanfare()
{
	Buf b( (size_t)( RATE * 2.6 ) );
	uint32_t s = 99;
	float hp = 0, prev = 0;
	for( size_t i = 0; i < b.size(); i++ )// crash cymbal
	{
		float t = i / (float)RATE;
		float n = frand( s );
		hp      = 0.85f * ( hp + n - prev );
		prev    = n;
		b[ i ] += hp * std::exp( -t * 2.8f ) * 0.16f;
	}
	const float chord[] = { 261.63f, 329.63f, 392.f, 523.25f };// C major
	for( float f : chord )
		for( size_t i = 0; i < (size_t)( RATE * 1.4 ); i++ )
		{
			float t   = i / (float)RATE;
			float env = std::min( 1.f, t / 0.02f ) * ( t < 0.25f ? 1.f : std::exp( -( t - 0.25f ) * 3.f ) );
			float saw = 0;
			for( int h = 1; h <= 6; h++ ) saw += std::sin( 2 * (float)M_PI * f * h * t + h ) / h;
			b[ i ] += saw * env * 0.075f;
		}
	const float arp[] = { 523.25f, 659.25f, 783.99f, 1046.5f, 1318.5f };
	for( int k = 0; k < 5; k++ ) addBell( b, 0.06f + k * 0.085f, arp[ k ], 0.16f, 2.6f );
	addBell( b, 0.55f, 2093.f, 0.08f, 3.5f );
	uint32_t r = 5;
	for( int k = 0; k < 14; k++ )// sparkles
	{
		float st = 0.4f + ( frand( r ) * 0.5f + 0.5f ) * 1.4f;
		float f  = 2500 + ( frand( r ) * 0.5f + 0.5f ) * 3500;
		addBell( b, st, f, 0.035f, 14.f );
	}
	return b;
}
// winners list appears: airy whoosh + two-note chime
static Buf makeListShow()
{
	Buf b( (size_t)( RATE * 1.3 ) );
	uint32_t s = 3;
	float lp1 = 0, lp2 = 0;
	for( size_t i = 0; i < (size_t)( RATE * 0.6 ); i++ )
	{
		float t   = i / (float)RATE;
		float x   = t / 0.6f;
		float cut = 0.02f + 0.25f * x;
		float n   = frand( s );
		lp1 += ( n - lp1 ) * cut;
		lp2 += ( lp1 - lp2 ) * cut;
		float env = std::sin( (float)M_PI * x );
		b[ i ] += ( lp1 - lp2 ) * env * env * 0.9f;
	}
	addBell( b, 0.38f, 1318.5f, 0.12f, 4.f );
	addBell( b, 0.50f, 1760.f, 0.12f, 3.5f );
	return b;
}
// view switch: very short soft swoosh
static Buf makeSwitch()
{
	Buf b( (size_t)( RATE * 0.25 ) );
	uint32_t s = 11;
	float lp = 0;
	for( size_t i = 0; i < b.size(); i++ )
	{
		float t = i / (float)RATE, x = t / 0.25f;
		lp += ( frand( s ) - lp ) * ( 0.05f + 0.3f * x );
		b[ i ] = lp * std::sin( (float)M_PI * x ) * 0.5f;
	}
	addBell( b, 0.05f, 880.f, 0.05f, 9.f );
	return b;
}

// randomizer name change: a soft, tone-less "card flip" (short filtered noise + tiny thump)
static Buf makeFlip()
{
	Buf b( (size_t)( RATE * 0.05 ) );
	uint32_t s = 21;
	float lp = 0, lp2 = 0;
	for( size_t i = 0; i < b.size(); i++ )
	{
		float t = i / (float)RATE;
		float n = frand( s );
		lp += ( n - lp ) * 0.5f;
		lp2 += ( lp - lp2 ) * 0.12f;
		float paper = ( lp - lp2 ) * std::min( 1.f, t / 0.0015f ) * std::exp( -t * 140 );
		float thump = std::sin( 2 * (float)M_PI * 180 * t ) * std::exp( -t * 120 ) * 0.25f;
		b[ i ] = ( paper * 0.8f + thump ) * 0.6f;
	}
	return b;
}

struct Bank
{
	Buf tick = makeTick(), blip = makeBlip(), flip = makeFlip(), fanfare = makeFanfare(), listShow = makeListShow(), viewSwitch = makeSwitch();
	static Bank& get()
	{
		static Bank b;
		return b;
	}
};

// ------------------------------------------------------------------------------------------
// mixer
// ------------------------------------------------------------------------------------------
struct Voice
{
	const Buf* buf;
	size_t pos;
	float gain, pan;
	float rate;// playback speed (pitch)
	double fpos;
};
// drum roll under a running draw (one per plugin instance)
struct Roll
{
	const void* owner;
	float level  = 0;// current
	float target = 0;// 0..1
	double phase = 0;
	float rate   = 16;// hits per second
	float hit    = 0, lp = 0, lp2 = 0;
	uint32_t seed = 1234;
};

class Mixer
{
public:
	static Mixer& get()
	{
		static Mixer m;
		return m;
	}
	void play( const Buf& b, float gain, float pan = 0.f, float rate = 1.f )
	{
		std::lock_guard< std::mutex > l( mtx );
		if( voices.size() > 48 ) voices.erase( voices.begin() );
		voices.push_back( { &b, 0, gain, pan, rate, 0.0 } );
	}
	void setRoll( const void* owner, float target, float hitsPerSec )
	{
		std::lock_guard< std::mutex > l( mtx );
		for( auto& r : rolls )
			if( r.owner == owner ) { r.target = target; r.rate = hitsPerSec; return; }
		Roll r;
		r.owner  = owner;
		r.target = target;
		r.rate   = hitsPerSec;
		rolls.push_back( r );
	}
	void removeOwner( const void* owner )
	{
		std::lock_guard< std::mutex > l( mtx );
		for( size_t i = 0; i < rolls.size(); i++ )
			if( rolls[ i ].owner == owner ) { rolls.erase( rolls.begin() + i ); break; }
	}
	void setMaster( float v ) { master.store( v ); }

	// fill interleaved stereo float
	void render( float* out, int frames )
	{
		std::memset( out, 0, sizeof( float ) * frames * 2 );
		std::lock_guard< std::mutex > l( mtx );
		const float m = master.load();
		for( size_t vi = 0; vi < voices.size(); )
		{
			Voice& v = voices[ vi ];
			float gl = v.gain * m * std::sqrt( 0.5f * ( 1 - v.pan ) ), gr = v.gain * m * std::sqrt( 0.5f * ( 1 + v.pan ) );
			int f = 0;
			for( ; f < frames; f++ )
			{
				size_t i = (size_t)v.fpos;
				if( i + 1 >= v.buf->size() ) break;
				float fr = (float)( v.fpos - i );
				float s  = ( *v.buf )[ i ] * ( 1 - fr ) + ( *v.buf )[ i + 1 ] * fr;
				out[ f * 2 ] += s * gl;
				out[ f * 2 + 1 ] += s * gr;
				v.fpos += v.rate;
			}
			if( f < frames ) voices.erase( voices.begin() + vi );
			else vi++;
		}
		for( auto& r : rolls )
		{
			for( int f = 0; f < frames; f++ )
			{
				r.level += ( r.target - r.level ) * 0.0004f;
				if( r.level < 1e-4f && r.target <= 0 ) { r.level = 0; continue; }
				r.phase += r.rate / RATE;
				if( r.phase >= 1.0 )
				{
					r.phase -= 1.0;
					r.hit = 0.75f + 0.25f * ( frand( r.seed ) * 0.5f + 0.5f );
				}
				r.hit *= 0.99885f;// ~20 ms per stroke: separate strokes, not a hiss
				float n = frand( r.seed );
				r.lp += ( n - r.lp ) * 0.22f; // darker snare
				r.lp2 += ( r.lp - r.lp2 ) * 0.05f;
				float body  = std::sin( (float)( r.phase * 2 * M_PI ) * 3.f ) * 0.25f;// a little drum skin tone
				float snare = ( ( r.lp - r.lp2 * 0.7f ) + body ) * r.hit * r.hit * r.hit;
				float s     = snare * r.level * 0.16f * m;
				out[ f * 2 ] += s;
				out[ f * 2 + 1 ] += s;
			}
		}
		for( int i = 0; i < frames * 2; i++ ) out[ i ] = std::tanh( out[ i ] * 2.4f );// gain + soft limit
	}

private:
	std::mutex mtx;
	std::vector< Voice > voices;
	std::vector< Roll > rolls;
	std::atomic< float > master{ 0.7f };
};

// ------------------------------------------------------------------------------------------
// output device
// ------------------------------------------------------------------------------------------
#ifdef _WIN32
struct WofWaveFmt
{
	unsigned short wFormatTag, nChannels;
	unsigned long nSamplesPerSec, nAvgBytesPerSec;
	unsigned short nBlockAlign, wBitsPerSample, cbSize;
};
struct WofWaveHdr
{
	char* lpData;
	unsigned long dwBufferLength, dwBytesRecorded;
	uintptr_t dwUser;
	unsigned long dwFlags, dwLoops;
	WofWaveHdr* lpNext;
	uintptr_t reserved;
};
typedef unsigned( __stdcall* PFN_waveOutOpen )( void**, unsigned, const WofWaveFmt*, uintptr_t, uintptr_t, unsigned long );
typedef unsigned( __stdcall* PFN_waveOutHdr )( void*, WofWaveHdr*, unsigned );
typedef unsigned( __stdcall* PFN_waveOutH )( void* );
#else
struct ASBD
{
	double mSampleRate;
	uint32_t mFormatID, mFormatFlags, mBytesPerPacket, mFramesPerPacket, mBytesPerFrame, mChannelsPerFrame, mBitsPerChannel, mReserved;
};
struct AQBuffer
{
	uint32_t mAudioDataBytesCapacity;
	void* mAudioData;
	uint32_t mAudioDataByteSize;
	void* mUserData;
	uint32_t mPacketDescriptionCapacity;
	void* mPacketDescriptions;
	uint32_t mPacketDescriptionCount;
};
typedef void* AQRef;
typedef void ( *AQCallback )( void*, AQRef, AQBuffer* );
typedef int32_t ( *PFN_NewOutput )( const ASBD*, AQCallback, void*, void*, void*, uint32_t, AQRef* );
typedef int32_t ( *PFN_Alloc )( AQRef, uint32_t, AQBuffer** );
typedef int32_t ( *PFN_Enqueue )( AQRef, AQBuffer*, uint32_t, const void* );
typedef int32_t ( *PFN_Start )( AQRef, const void* );
typedef int32_t ( *PFN_StopDispose )( AQRef, unsigned char );
#endif

class Engine
{
public:
	static Engine& get()
	{
		static Engine e;
		return e;
	}
	// plugin instances register so the device can be closed when the last one goes away
	void addUser() { std::lock_guard< std::mutex > l( m ); users++; }
	void removeUser()
	{
		std::lock_guard< std::mutex > l( m );
		if( --users <= 0 ) { users = 0; closeLocked(); }
	}
	void ensureOpen()
	{
		std::lock_guard< std::mutex > l( m );
		if( !open && !failed ) openLocked();
	}
	~Engine() { std::lock_guard< std::mutex > l( m ); closeLocked(); }

private:
	std::mutex m;
	int users   = 0;
	bool open   = false, failed = false;
	static const int FRAMES = 1024;
#ifdef _WIN32
	void* wave = nullptr;
	WofWaveHdr hdr[ 3 ];
	std::vector< short > data[ 3 ];
	std::thread th;
	std::atomic< bool > run{ false };
	PFN_waveOutHdr pWrite = nullptr, pPrepare = nullptr, pUnprepare = nullptr;
	PFN_waveOutH pReset = nullptr, pClose = nullptr;

	void fill( int i )
	{
		static thread_local std::vector< float > f( FRAMES * 2 );
		Mixer::get().render( f.data(), FRAMES );
		for( int k = 0; k < FRAMES * 2; k++ ) data[ i ][ k ] = (short)std::lround( std::max( -1.f, std::min( 1.f, f[ k ] ) ) * 32000.f );
	}
	void openLocked()
	{
		HMODULE lib = LoadLibraryA( "winmm.dll" );
		if( !lib ) { failed = true; return; }
		auto pOpen = (PFN_waveOutOpen)GetProcAddress( lib, "waveOutOpen" );
		pPrepare   = (PFN_waveOutHdr)GetProcAddress( lib, "waveOutPrepareHeader" );
		pUnprepare = (PFN_waveOutHdr)GetProcAddress( lib, "waveOutUnprepareHeader" );
		pWrite     = (PFN_waveOutHdr)GetProcAddress( lib, "waveOutWrite" );
		pReset     = (PFN_waveOutH)GetProcAddress( lib, "waveOutReset" );
		pClose     = (PFN_waveOutH)GetProcAddress( lib, "waveOutClose" );
		if( !pOpen || !pPrepare || !pUnprepare || !pWrite || !pReset || !pClose ) { failed = true; return; }
		WofWaveFmt fmt = { 1, 2, (unsigned long)RATE, (unsigned long)RATE * 4, 4, 16, 0 };
		if( pOpen( &wave, 0xFFFFFFFFu, &fmt, 0, 0, 0 ) != 0 ) { failed = true; wave = nullptr; return; }
		for( int i = 0; i < 3; i++ )
		{
			data[ i ].assign( FRAMES * 2, 0 );
			std::memset( &hdr[ i ], 0, sizeof hdr[ i ] );
			hdr[ i ].lpData         = (char*)data[ i ].data();
			hdr[ i ].dwBufferLength = FRAMES * 4;
			pPrepare( wave, &hdr[ i ], sizeof( WofWaveHdr ) );
			fill( i );
			pWrite( wave, &hdr[ i ], sizeof( WofWaveHdr ) );
		}
		run  = true;
		open = true;
		th   = std::thread( [ this ] {
            while( run )
            {
                for( int i = 0; i < 3; i++ )
                    if( hdr[ i ].dwFlags & 1 /*WHDR_DONE*/ )
                    {
                        fill( i );
                        hdr[ i ].dwFlags &= ~1ul;
                        pWrite( wave, &hdr[ i ], sizeof( WofWaveHdr ) );
                    }
                std::this_thread::sleep_for( std::chrono::milliseconds( 4 ) );
            }
		} );
	}
	void closeLocked()
	{
		if( !open ) return;
		run = false;
		if( th.joinable() ) th.join();
		pReset( wave );
		for( int i = 0; i < 3; i++ ) pUnprepare( wave, &hdr[ i ], sizeof( WofWaveHdr ) );
		pClose( wave );
		wave = nullptr;
		open = false;
	}
#else
	AQRef queue = nullptr;
	PFN_StopDispose pStop = nullptr, pDispose = nullptr;

	static void callback( void* user, AQRef q, AQBuffer* b )
	{
		Engine* e = (Engine*)user;
		Mixer::get().render( (float*)b->mAudioData, FRAMES );
		b->mAudioDataByteSize = FRAMES * 8;
		e->pEnqueue( q, b, 0, nullptr );
	}
	PFN_Enqueue pEnqueue = nullptr;
	void openLocked()
	{
		void* lib = dlopen( "/System/Library/Frameworks/AudioToolbox.framework/AudioToolbox", RTLD_LAZY | RTLD_LOCAL );
		if( !lib ) { failed = true; return; }
		auto pNew   = (PFN_NewOutput)dlsym( lib, "AudioQueueNewOutput" );
		auto pAlloc = (PFN_Alloc)dlsym( lib, "AudioQueueAllocateBuffer" );
		pEnqueue    = (PFN_Enqueue)dlsym( lib, "AudioQueueEnqueueBuffer" );
		auto pStart = (PFN_Start)dlsym( lib, "AudioQueueStart" );
		pStop       = (PFN_StopDispose)dlsym( lib, "AudioQueueStop" );
		pDispose    = (PFN_StopDispose)dlsym( lib, "AudioQueueDispose" );
		if( !pNew || !pAlloc || !pEnqueue || !pStart || !pStop || !pDispose ) { failed = true; return; }
		ASBD fmt = { (double)RATE, 0x6C70636Du /*lpcm*/, 1u | 8u /*float|packed*/, 8, 1, 8, 2, 32, 0 };
		if( pNew( &fmt, &Engine::callback, this, nullptr, nullptr, 0, &queue ) != 0 ) { failed = true; queue = nullptr; return; }
		for( int i = 0; i < 3; i++ )
		{
			AQBuffer* b = nullptr;
			if( pAlloc( queue, FRAMES * 8, &b ) != 0 || !b ) continue;
			callback( this, queue, b );
		}
		if( pStart( queue, nullptr ) != 0 ) { pDispose( queue, 1 ); queue = nullptr; failed = true; return; }
		open = true;
	}
	void closeLocked()
	{
		if( !open ) return;
		pStop( queue, 1 );
		pDispose( queue, 1 );
		queue = nullptr;
		open  = false;
	}
#endif
};

}// namespace sfx
