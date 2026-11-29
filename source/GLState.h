#pragma once

#include <FFGLSDK.h>

namespace schlieren
{
/**
    Everything of the host's that InitGL, ProcessOpenGL and DeInitGL touch,
    put back as it was: the fleet's `HostGLState`, saved on the way in and
    restored on every way out, the early failures included.

    FFGL asks for the context back in a default state, but a host keeps its
    own state bound across a plugin call and draws the rest of the composition
    with whatever it finds, so "as found" is the only safe answer. What this
    replaced (`ScopedGLState`, radar's) restored the viewport, the blend, the
    vertex array, the array buffer and the active unit, and left a trail the
    rest of the time: every `ffglex::Scoped*` binding resets to 0 on exit
    rather than to what was bound, so the host's program was left at 0; the
    passes unbound units 0 and 1 by hand; the plan's upload, the data textures
    made in InitGL and every new pass buffer bound on whichever unit the HOST
    had active and left that unit's texture at 0; and InitGL's screen quad
    (ffglex::FFGLScreenQuad::Initialise, under scoped VAO and VBO bindings)
    left the host's vertex array and array buffer at 0, with no guard at all.

    It also gives the passes the state they assume: no blending, no depth
    test, no scissor, no culling (any of which the host may have left on, and
    each of which turns a full-screen pass into something else), every colour
    channel written, texture unit 0 active, and no pixel unpack buffer, with
    rows read packed -- a host's unpack buffer would turn the plan's upload
    pointer into an offset into it.
*/
struct HostGLState
{
	/// The field and composite passes bind units 0 and 1; the abel pass, the
	/// plan's upload, the data textures and the pass buffers' allocation bind
	/// on unit 0, which this makes active before any of them.
	static constexpr int kUnits = 2;

	GLint viewport[ 4 ]      = {};
	GLfloat clearColour[ 4 ] = {};
	GLboolean colourMask[ 4 ] = { GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE };
	GLboolean blend = GL_FALSE, depthTest = GL_FALSE, scissorTest = GL_FALSE, cullFace = GL_FALSE;
	GLboolean programPointSize = GL_FALSE;
	GLint blendSrcRGB = GL_ONE, blendDstRGB = GL_ZERO, blendSrcAlpha = GL_ONE, blendDstAlpha = GL_ZERO;
	GLint program = 0, vertexArray = 0, arrayBuffer = 0, packBuffer = 0, unpackBuffer = 0;
	GLint drawFramebuffer = 0, readFramebuffer = 0;
	GLint packAlignment = 4, packRowLength = 0, unpackAlignment = 4, unpackRowLength = 0;
	GLint unpackSkipPixels = 0, unpackSkipRows = 0;
	GLint activeTexture = GL_TEXTURE0;
	GLint textures[ kUnits ] = {};

	HostGLState()
	{
		glGetIntegerv( GL_VIEWPORT, viewport );
		//The clear colour is state too, and a new pass buffer is cleared with
		//its own. A host that clears with its colour after we return would
		//otherwise clear to ours.
		glGetFloatv( GL_COLOR_CLEAR_VALUE, clearColour );
		glGetBooleanv( GL_COLOR_WRITEMASK, colourMask );
		blend            = glIsEnabled( GL_BLEND );
		depthTest        = glIsEnabled( GL_DEPTH_TEST );
		scissorTest      = glIsEnabled( GL_SCISSOR_TEST );
		cullFace         = glIsEnabled( GL_CULL_FACE );
		programPointSize = glIsEnabled( GL_PROGRAM_POINT_SIZE );
		glGetIntegerv( GL_BLEND_SRC_RGB, &blendSrcRGB );
		glGetIntegerv( GL_BLEND_DST_RGB, &blendDstRGB );
		glGetIntegerv( GL_BLEND_SRC_ALPHA, &blendSrcAlpha );
		glGetIntegerv( GL_BLEND_DST_ALPHA, &blendDstAlpha );
		glGetIntegerv( GL_CURRENT_PROGRAM, &program );
		glGetIntegerv( GL_VERTEX_ARRAY_BINDING, &vertexArray );
		glGetIntegerv( GL_ARRAY_BUFFER_BINDING, &arrayBuffer );
		glGetIntegerv( GL_PIXEL_PACK_BUFFER_BINDING, &packBuffer );
		glGetIntegerv( GL_PIXEL_UNPACK_BUFFER_BINDING, &unpackBuffer );
		glGetIntegerv( GL_DRAW_FRAMEBUFFER_BINDING, &drawFramebuffer );
		glGetIntegerv( GL_READ_FRAMEBUFFER_BINDING, &readFramebuffer );
		glGetIntegerv( GL_PACK_ALIGNMENT, &packAlignment );
		glGetIntegerv( GL_PACK_ROW_LENGTH, &packRowLength );
		glGetIntegerv( GL_UNPACK_ALIGNMENT, &unpackAlignment );
		glGetIntegerv( GL_UNPACK_ROW_LENGTH, &unpackRowLength );
		glGetIntegerv( GL_UNPACK_SKIP_PIXELS, &unpackSkipPixels );
		glGetIntegerv( GL_UNPACK_SKIP_ROWS, &unpackSkipRows );
		glGetIntegerv( GL_ACTIVE_TEXTURE, &activeTexture );
		for( int u = 0; u < kUnits; ++u )
		{
			glActiveTexture( static_cast< GLenum >( GL_TEXTURE0 + u ) );
			glGetIntegerv( GL_TEXTURE_BINDING_2D, &textures[ u ] );
		}
		glActiveTexture( GL_TEXTURE0 );

		glDisable( GL_BLEND );
		glDisable( GL_DEPTH_TEST );
		glDisable( GL_SCISSOR_TEST );
		glDisable( GL_CULL_FACE );
		glColorMask( GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE );
		glBindBuffer( GL_PIXEL_UNPACK_BUFFER, 0 );
		glPixelStorei( GL_UNPACK_ROW_LENGTH, 0 );
		glPixelStorei( GL_UNPACK_SKIP_PIXELS, 0 );
		glPixelStorei( GL_UNPACK_SKIP_ROWS, 0 );
	}

	~HostGLState()
	{
		for( int u = kUnits - 1; u >= 0; --u )
		{
			glActiveTexture( static_cast< GLenum >( GL_TEXTURE0 + u ) );
			glBindTexture( GL_TEXTURE_2D, static_cast< GLuint >( textures[ u ] ) );
		}
		glActiveTexture( static_cast< GLenum >( activeTexture ) );
		glUseProgram( static_cast< GLuint >( program ) );
		glBindVertexArray( static_cast< GLuint >( vertexArray ) );
		glBindBuffer( GL_ARRAY_BUFFER, static_cast< GLuint >( arrayBuffer ) );
		glBindBuffer( GL_PIXEL_PACK_BUFFER, static_cast< GLuint >( packBuffer ) );
		glBindBuffer( GL_PIXEL_UNPACK_BUFFER, static_cast< GLuint >( unpackBuffer ) );
		glBindFramebuffer( GL_DRAW_FRAMEBUFFER, static_cast< GLuint >( drawFramebuffer ) );
		glBindFramebuffer( GL_READ_FRAMEBUFFER, static_cast< GLuint >( readFramebuffer ) );
		glPixelStorei( GL_PACK_ALIGNMENT, packAlignment );
		glPixelStorei( GL_PACK_ROW_LENGTH, packRowLength );
		glPixelStorei( GL_UNPACK_ALIGNMENT, unpackAlignment );
		glPixelStorei( GL_UNPACK_ROW_LENGTH, unpackRowLength );
		glPixelStorei( GL_UNPACK_SKIP_PIXELS, unpackSkipPixels );
		glPixelStorei( GL_UNPACK_SKIP_ROWS, unpackSkipRows );
		glViewport( viewport[ 0 ], viewport[ 1 ], viewport[ 2 ], viewport[ 3 ] );
		glClearColor( clearColour[ 0 ], clearColour[ 1 ], clearColour[ 2 ], clearColour[ 3 ] );
		glColorMask( colourMask[ 0 ], colourMask[ 1 ], colourMask[ 2 ], colourMask[ 3 ] );
		glBlendFuncSeparate( static_cast< GLenum >( blendSrcRGB ), static_cast< GLenum >( blendDstRGB ),
		                     static_cast< GLenum >( blendSrcAlpha ), static_cast< GLenum >( blendDstAlpha ) );
		set( GL_BLEND, blend );
		set( GL_DEPTH_TEST, depthTest );
		set( GL_SCISSOR_TEST, scissorTest );
		set( GL_CULL_FACE, cullFace );
		set( GL_PROGRAM_POINT_SIZE, programPointSize );
	}

	HostGLState( const HostGLState& )            = delete;
	HostGLState& operator=( const HostGLState& ) = delete;

private:
	static void set( GLenum cap, GLboolean on )
	{
		if( on )
			glEnable( cap );
		else
			glDisable( cap );
	}
};

/// Unbind texture units 0 .. count-1 and leave unit 0 active. For a pass
/// that binds its units by hand: the scoped bindings reset to 0 on exit on
/// whichever unit is active THEN, and interleaving them is right only for two
/// units. The host's own bindings come back from HostGLState.
inline void unbindTextureUnits( int count )
{
	for( int unit = count - 1; unit >= 0; --unit )
	{
		glActiveTexture( static_cast< GLenum >( GL_TEXTURE0 + unit ) );
		glBindTexture( GL_TEXTURE_2D, 0 );
	}
}

/// Bind `texture` to `unit` by hand.
inline void bindUnit( int unit, GLuint texture )
{
	glActiveTexture( static_cast< GLenum >( GL_TEXTURE0 + unit ) );
	glBindTexture( GL_TEXTURE_2D, texture );
}

} // namespace schlieren
