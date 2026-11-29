#pragma once

#include "Air.h"
#include "Audio.h"
#include "Controls.h"
#include "PassBuffer.h"
#include "Shaders.h"

#include <FFGLSDK.h>

// After FFGLSDK.h, which is where FFUInt32 comes from.
#include "StoatworksAboutParams.h"

namespace schlieren
{
/**
    The plugin.

    Two models in sequence: the air (Air.h and Acoustics.h, on the CPU: which
    pulses are in flight and what their shells look like) and the light
    (Shaders.h, on the GPU: what the beam sees of them, then the optics). See
    AGENTS.md for why each is built the way it is.
*/
class SchlierenPlugin : public CFFGLPlugin
{
public:
	SchlierenPlugin();

	FFResult InitGL( const FFGLViewportStruct* viewport ) override;
	FFResult ProcessOpenGL( ProcessOpenGLStruct* input ) override;
	FFResult DeInitGL() override;

	FFResult SetFloatParameter( unsigned int index, float value ) override;
	float GetFloatParameter( unsigned int index ) override;

	char* GetTextParameter( unsigned int index ) override;

	/// Declared only so the About line can accept its own default.
	/// instantiateGL pushes every declared default back through the setters on
	/// a fresh instance and deletes the instance if one fails, and
	/// CFFGLPlugin's SetTextParameter is a stub that returns exactly that
	/// failure -- so without this override no real host can load the plugin,
	/// while every offline harness here carries on passing.
	FFResult SetTextParameter( unsigned int index, const char* value ) override;

	FFResult SetTime( double time ) override;
	void SetBeatInfo( float bpm, float barPhase ) override;

	//-------------------------------------------------------------------
	// For the harness. Nothing in the plugin's own operation calls these;
	// they exist so `sztest` can measure what the shipping passes produced,
	// rather than a copy of it computed for the test.
	//-------------------------------------------------------------------

	/// The offline harness DECLARES its clock unit (seconds) rather than
	/// letting the plugin vote on it against the wall clock -- a harness
	/// renders hundreds of frames a second, which the vote would read as
	/// milliseconds.
	void SetClockScaleForTest( double scale )
	{
		clockScale = scale;
	}
	/// The wall clock the unit vote and the fallback clock read, in seconds,
	/// instead of steady_clock: `sztest --clock` moves it in step with the
	/// host's, draws of one instant included. Negative: the real one.
	void SetWallClockForTest( double seconds )
	{
		wallOverride = seconds;
	}
	/// What the vote settled on: 1 (seconds), 0.001 (milliseconds), or 0 (not
	/// yet).
	double ClockScale() const
	{
		return clockScale;
	}
	void SetHooksForTest( int bits )
	{
		hooks = bits;
	}
	void SetAirHooksForTest( int bits )
	{
		air.SetHooksForTest( bits );
	}
	/// -1 makes every wall pressure-release: the --walls negative control.
	void SetReflectionSignForTest( double sign )
	{
		reflectionSign = sign;
	}
	/// Fire the harness's shapes (Box, NWave), which the host never sees.
	void SetShapeForTest( acoustics::Shape shape )
	{
		shapeOverride = static_cast< int >( shape );
	}
	/// The --resize negative control: a new raster forgets the air.
	void SetResizeClearsForTest( bool clears )
	{
		resizeClears = clears;
	}
	/// The --negative controls for the clock and the audio. 0 ships.
	enum ClockHook : int
	{
		kClockHookEveryDraw    = 1 << 0,///< every draw counts, a repeat of the instant included
		kClockHookNoSwitchStep = 1 << 1,///< the frame the unit is settled on takes no step
		kClockHookSnapAudio    = 1 << 2,///< the analyser applies a whole release on a frame with no time in it
		kClockHookNoFieldCache = 1 << 3,///< a repeat draw builds the field again (the old cost; also --instant's reference)
		kClockHookStaleField   = 1 << 4 ///< a repeat draw keeps the field whatever changed since the draw that built it
	};
	void SetClockHooksForTest( int bits )
	{
		clockHooks = bits;
	}

	/// P on the frame and its one-pixel margin, ( w + 2 ) x ( h + 2 ), R32F, Pa m.
	GLuint PressureTextureID() const
	{
		return pressure.TextureID();
	}
	/// The projection table, kLutSize x Air::kMaxPulses, R32F, Pa m.
	GLuint TableTextureID() const
	{
		return table.TextureID();
	}
	/// How many draws built the field (the plan, its upload and the table and
	/// field passes). A repeat draw of an instant shows the one already built.
	unsigned long long FieldBuildsForTest() const
	{
		return fieldBuilds;
	}
	/// What the last frame sent to the GPU.
	const Plan& LastPlan() const
	{
		return plan;
	}
	const Air& AirState() const
	{
		return air;
	}
	const audio::Analyser& AnalyserState() const
	{
		return analyser;
	}
	/// The frame, metres, as of the last frame.
	double FrameWidthMetres() const
	{
		return frameWidth;
	}
	double FrameHeightMetres() const
	{
		return frameHeight;
	}

private:
	bool repeatDraw();
	double UpdateClock();
	void UpdateAudio( double dt );
	bool ensureBuffers( GLsizei width, GLsizei height );
	void uploadPlan();
	/// DeInitGL's work, without its guard: InitGL's failures call it inside
	/// InitGL's own.
	void releaseGL();

	float params[ PT_COUNT ] = {};

	ffglex::FFGLShader abelShader;
	ffglex::FFGLShader fieldShader;
	ffglex::FFGLShader compositeShader;
	ffglex::FFGLScreenQuad quad;

	PassBuffer table;   ///< R32F, kLutSize x kMaxPulses: P( rho ) per pulse
	PassBuffer pressure;///< R32F, ( w + 2 ) x ( h + 2 ): P on the frame
	GLuint profileTexture = 0;///< RG32F, kMaxVertices x kMaxPulses: the shells
	GLuint termTexture    = 0;///< RGBA32F, kMaxTerms x 1: the images
	float rows[ Air::kMaxPulses * 4 ] = {};

	Air air;
	Plan plan;
	audio::Analyser analyser;

	/// What the field in `pressure` (and `plan`) was built from, beyond the
	/// air: a repeat draw with all of it the same reuses them.
	struct FieldKey
	{
		bool valid     = false;
		GLsizei width  = 0, height = 0;
		int walls      = -1;
		int hooks      = 0;
		double reflection = 0.0, frameWidth = 0.0, visible = 0.0;
		bool operator==( const FieldKey& o ) const
		{
			return valid && o.valid && width == o.width && height == o.height && walls == o.walls && hooks == o.hooks
			       && reflection == o.reflection && frameWidth == o.frameWidth && visible == o.visible;
		}
	};
	FieldKey fieldKey;
	unsigned long long fieldBuilds = 0;

	double frameWidth  = 6.0;
	double frameHeight = 3.375;

	//-------------------------------------------------------------------
	// Time. See rosette: the host's clock unit is voted on against the wall
	// clock, because Resolume has sent both seconds and milliseconds.
	//-------------------------------------------------------------------
	/// A draw whose host time moved by less than this is a repeat of the last.
	static constexpr double kRepeatSeconds = 0.0005;
	/// More repeats than this in a row is a host clock that has stopped.
	static constexpr int kMaxRepeats = 8;

	double hostTime     = -1.0;
	double lastRawTime  = -1.0;
	double lastWallTime = -1.0;
	double wallStart    = -1.0;
	double wallOverride = -1.0;
	double clockScale   = 0.0;
	int secondsVotes    = 0;
	int millisVotes     = 0;
	int clockFrames     = 0;
	double now          = 0.0;
	double lastNow      = -1.0;
	double lastDrawHostTime = -1.0;///< raw host time of the last draw that counted
	int repeatRun           = 0;

	//-------------------------------------------------------------------
	// The beat, as SetBeatInfo last said.
	//-------------------------------------------------------------------
	float bpm          = 120.0f;
	float barPhase     = 0.0f;
	float lastBarPhase = -1.0f;
	bool hostBeatSeen  = false;

	//-------------------------------------------------------------------
	// Presses.
	//-------------------------------------------------------------------
	int firePresses   = 0;
	bool fireHeld     = false;
	bool clearWanted  = false;
	bool clearHeld    = false;

	int hooks             = 0;
	int clockHooks        = 0;
	double reflectionSign = 1.0;
	int shapeOverride     = -1;
	bool resizeClears     = false;
	GLsizei lastWidth     = 0;
	GLsizei lastHeight    = 0;
};

} // namespace schlieren
