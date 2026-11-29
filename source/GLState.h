#pragma once

#include <FFGLSDK.h>

namespace tonerfx
{
/**
	The host's GL state, taken on the way into a GL call and put back on every
	way out: the fleet's `HostGLState`, cut to what this plugin touches.

	Eleven passes a generation bind framebuffers, viewports, programs, a VAO
	and textures on units 0 and 1, and every `ffglex::Scoped*` (the shader
	bindings, the composite's two sampler activations and texture bindings,
	the VAO inside `FFGLScreenQuad::Draw`, the texture binding inside
	`PassBuffer::Ensure`) CLEARS its binding to 0 on exit rather than
	restoring it. `PassBuffer::Clear`, on the first frame and on every
	resize, sets the clear colour to transparent black and leaves it there.
	FFGL says a host hands over its context in a default state, so on a
	conforming host most of this is the same thing; on one that is not, the
	host's program, active unit, both units' textures, vertex array, read
	framebuffer and clear colour were left as this plugin's.

	And every pass REPLACES what is in its target, so blending, a depth test,
	face culling and a scissor are switched off while it draws: with a host's
	additive blend left on, each pass was added to the last frame's buffer;
	with its scissor, the page was clipped (and the 1 x 1 AE reading, at the
	origin, could fall outside it); with both faces culled, nothing was drawn
	at all. Put back as found afterwards.

	The host's active unit is taken and unit 0 made active straight away, so
	nothing this plugin does reaches a unit beyond 0 and 1.

	Declare it BEFORE any Scoped* object, so it is destroyed after them and
	has the last word. Nothing in the plugin touches pixel-store state;
	`totest --glstate` dirties that too, and checks it.
*/
class HostGLState
{
public:
	HostGLState()
	{
		glGetIntegerv( GL_CURRENT_PROGRAM, &program );
		glGetIntegerv( GL_ACTIVE_TEXTURE, &activeTexture );
		glGetIntegerv( GL_VERTEX_ARRAY_BINDING, &vertexArray );
		glGetIntegerv( GL_ARRAY_BUFFER_BINDING, &arrayBuffer );
		glGetIntegerv( GL_DRAW_FRAMEBUFFER_BINDING, &drawFramebuffer );
		glGetIntegerv( GL_READ_FRAMEBUFFER_BINDING, &readFramebuffer );
		glGetIntegerv( GL_VIEWPORT, viewport );
		glGetFloatv( GL_COLOR_CLEAR_VALUE, clearColour );
		for( GLint u = 0; u < kUnits; ++u )
		{
			glActiveTexture( static_cast< GLenum >( GL_TEXTURE0 + u ) );
			glGetIntegerv( GL_TEXTURE_BINDING_2D, &textures[ u ] );
		}
		glActiveTexture( GL_TEXTURE0 );

		blend       = glIsEnabled( GL_BLEND );
		depthTest   = glIsEnabled( GL_DEPTH_TEST );
		cullFace    = glIsEnabled( GL_CULL_FACE );
		scissorTest = glIsEnabled( GL_SCISSOR_TEST );
		glDisable( GL_BLEND );
		glDisable( GL_DEPTH_TEST );
		glDisable( GL_CULL_FACE );
		glDisable( GL_SCISSOR_TEST );
	}

	~HostGLState()
	{
		for( GLint u = kUnits - 1; u >= 0; --u )
		{
			glActiveTexture( static_cast< GLenum >( GL_TEXTURE0 + u ) );
			glBindTexture( GL_TEXTURE_2D, static_cast< GLuint >( textures[ u ] ) );
		}
		glActiveTexture( static_cast< GLenum >( activeTexture ) );
		glUseProgram( static_cast< GLuint >( program ) );
		glBindVertexArray( static_cast< GLuint >( vertexArray ) );
		glBindBuffer( GL_ARRAY_BUFFER, static_cast< GLuint >( arrayBuffer ) );
		glBindFramebuffer( GL_DRAW_FRAMEBUFFER, static_cast< GLuint >( drawFramebuffer ) );
		glBindFramebuffer( GL_READ_FRAMEBUFFER, static_cast< GLuint >( readFramebuffer ) );
		glViewport( viewport[ 0 ], viewport[ 1 ], viewport[ 2 ], viewport[ 3 ] );
		glClearColor( clearColour[ 0 ], clearColour[ 1 ], clearColour[ 2 ], clearColour[ 3 ] );
		Set( GL_BLEND, blend );
		Set( GL_DEPTH_TEST, depthTest );
		Set( GL_CULL_FACE, cullFace );
		Set( GL_SCISSOR_TEST, scissorTest );
	}

	HostGLState( const HostGLState& )            = delete;
	HostGLState& operator=( const HostGLState& ) = delete;

private:
	static void Set( GLenum cap, GLboolean on )
	{
		if( on )
			glEnable( cap );
		else
			glDisable( cap );
	}

	static constexpr GLint kUnits = 2;///< the most any pass binds
	GLint program         = 0;
	GLint activeTexture   = GL_TEXTURE0;
	GLint vertexArray     = 0;
	GLint arrayBuffer     = 0;
	GLint drawFramebuffer = 0;
	GLint readFramebuffer = 0;
	GLint viewport[ 4 ]   = {};
	GLfloat clearColour[ 4 ] = {};
	GLint textures[ kUnits ] = {};
	GLboolean blend = GL_FALSE, depthTest = GL_FALSE, cullFace = GL_FALSE, scissorTest = GL_FALSE;
};

} // namespace tonerfx
