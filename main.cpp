#include <cmath>
#include <SDL3/SDL.h>

/*** Type definitions ***/
typedef struct {
    float x;
    float y;
    float z;
} Point3d;

/*** Constants ***/
constexpr char TITLE[] = "3D Cube";

constexpr int SCREEN_WIDTH = 640;
constexpr int SCREEN_HEIGHT = 480;

// Center coordinates
constexpr int CENTER_X = SCREEN_WIDTH / 2;
constexpr int CENTER_Y = SCREEN_HEIGHT / 2;

// Dark gray background
constexpr SDL_Color CLEAR_COLOR = { 0x13, 0x13, 0x13, 0xff };

// Target frames per second
constexpr int FPS = 60;
// Nanoseconds per frame for specified FPS
constexpr Uint64 TARGET_FRAME_NS = 1000000000 / FPS;

// Angle increment for each frame
constexpr float ANGLE_INC = 0.04f;

// View distance for projection
constexpr float VIEW_DIST = 40.0f;

constexpr int NUM_CUBE_VERT = 8;

constexpr int NUM_FACES = 6;
constexpr int NUM_VERT_PER_FACE = 4;
constexpr int FACE_VERT_IDX[NUM_FACES][NUM_VERT_PER_FACE] = {
    { 0, 1, 2, 3 },
    { 4, 5, 6, 7 },

    { 0, 1, 5, 4 },
    { 2, 3, 7, 6 },

    { 0, 4, 7, 3 },
    { 1, 5, 6, 2 }
};

// Color of each face
constexpr int NUM_COLOR_CHANNELS = 3;
constexpr float FACE_COLOR[NUM_FACES][NUM_COLOR_CHANNELS] = {
    //R, G, B
    { 0, 0, .75 },
    { 0, .75, 0 },

    { .75, 0, 0 },
    { .75, .75, 0 },

    { .75, 0, .75 },
    { 0, .75, .75 }
};

// Indices of normals used for back-face culling calculation
constexpr int NUM_ENDPOINTS = 2;
constexpr int NORMAL_IDX[NUM_FACES][NUM_ENDPOINTS] = {
    { 0, 4 },
    { 4, 0 },

    { 0, 3 },
    { 3, 0 },

    { 0, 1 },
    { 1, 0 }
};

constexpr Point3d cubeVertices[NUM_CUBE_VERT] = {
    { CENTER_X - 10, CENTER_Y - 10, 10 },
    { CENTER_X + 10, CENTER_Y - 10, 10 },
    { CENTER_X + 10, CENTER_Y + 10, 10 },
    { CENTER_X - 10, CENTER_Y + 10, 10 },

    { CENTER_X - 10, CENTER_Y - 10, -10 },
    { CENTER_X + 10, CENTER_Y - 10, -10 },
    { CENTER_X + 10, CENTER_Y + 10, -10 },
    { CENTER_X - 10, CENTER_Y + 10, -10 }
};



/*** Globals ***/
SDL_Window* window = NULL;
SDL_Renderer* renderer = NULL;
Point3d transformedVertices[NUM_CUBE_VERT];
SDL_Vertex renderVertices[NUM_CUBE_VERT]; // Vertices for rendering
float angle = 0.0f;
Uint64 frameStart = 0; // Time at the start of the frame
Uint64 frameTime = 0; // Time elapsed rendering the frame

/*** Function definitions ***/
inline Point3d rotX( const Point3d p, const float angle )
{
    const float cosVal = cosf( angle );
    const float sinVal = sinf( angle );
    Point3d newPoint = {
        p.x,
        cosVal * ( p.y - CENTER_Y ) + ( -sinVal * p.z ) + CENTER_Y,
        sinVal * ( p.y - CENTER_Y ) + cosVal * p.z
    };
    return newPoint;
}

inline Point3d rotY( const Point3d p, const float angle )
{
    const float cosVal = cosf( angle );
    const float sinVal = sinf( angle );
    Point3d newPoint = {
         cosVal * ( p.x - CENTER_X ) + sinVal * p.z + CENTER_X,
        p.y,
        -sinVal * ( p.x - CENTER_X ) + cosVal * p.z
    };
    return newPoint;
}

inline Point3d rotZ( const Point3d p, const float angle )
{
    const float cosVal = cosf( angle );
    const float sinVal = sinf( angle );
    Point3d newPoint = {
        cosVal * ( p.x - CENTER_X ) + -sinVal * ( p.y - CENTER_Y ) + CENTER_X,
        sinVal * ( p.x - CENTER_X ) +  cosVal * ( p.y - CENTER_Y ) + CENTER_Y,
        p.z
    };
    return newPoint;
}

inline Point3d project( const Point3d p )
{
    const float z = ( 200.0f / ( VIEW_DIST + p.z ));
    Point3d newPoint = {
        z * (p.x - CENTER_X) + CENTER_X,
        z * (p.y - CENTER_Y) + CENTER_Y,
        p.z
    };
    return newPoint;
}

int main( int argc, char* argv[] )
{
    // Initialize SDL
    if ( ! SDL_Init( SDL_INIT_VIDEO ) )
    {
        SDL_Log( "Failed to initialize SDL!\n%s", SDL_GetError() );
    }
    else
    {
        // Create window and renderer
        if ( ! SDL_CreateWindowAndRenderer( TITLE, SCREEN_WIDTH, SCREEN_HEIGHT, 0, &window, &renderer ) )
        {
            SDL_Log( "Failed to create window and renderer!\n%s", SDL_GetError() );
        }
        else
        {
            // Main loop
            SDL_Event e;
            bool quit = false;
            while( ! quit )
            {
                // Start timer
                frameStart = SDL_GetTicksNS();

                // Exit loop if window is closed or escape key is pressed
                 while( SDL_PollEvent( &e ) )
                 {
                    quit = ( e.type == SDL_EVENT_QUIT ) || ( e.type == SDL_EVENT_KEY_DOWN && e.key.key == SDLK_ESCAPE );
                 }

                // Clear screen
                SDL_SetRenderDrawColor( renderer, CLEAR_COLOR.r, CLEAR_COLOR.g, CLEAR_COLOR.b, CLEAR_COLOR.a );
                SDL_RenderClear( renderer );

                // Rotate vertices
                for ( int i = 0; i < NUM_CUBE_VERT; i++ )
                {
                    Point3d transformedVertex = rotX( cubeVertices[i], angle );
                    transformedVertex = rotY( transformedVertex, angle );
                    //transformedPoint = rotZ( transformedPoint, angle );

                    transformedVertices[i] = transformedVertex;

                    transformedVertex = project( transformedVertex );

                    // Update vertices used for rendering
                    renderVertices[i].position.x = transformedVertex.x;
                    renderVertices[i].position.y = transformedVertex.y;
                }

                // Render faces
                constexpr int TRIANGLE_IDX_SIZE = 6;
                int triangleIndices[TRIANGLE_IDX_SIZE] = { 0, 1, 2, 2, 0, 3 };
                for ( int faceIdx = 0; faceIdx < NUM_FACES; faceIdx++ )
                {
                    // Discard side if not facing viewer
                    bool facingAway = transformedVertices[NORMAL_IDX[faceIdx][0]].z - transformedVertices[NORMAL_IDX[faceIdx][1]].z >= -5;
                    if (facingAway)
                    {
                        continue;
                    }

                    // Vertices of face to render
                    SDL_Vertex face[NUM_VERT_PER_FACE] = {
                        renderVertices[FACE_VERT_IDX[faceIdx][0]],
                        renderVertices[FACE_VERT_IDX[faceIdx][1]],
                        renderVertices[FACE_VERT_IDX[faceIdx][2]],
                        renderVertices[FACE_VERT_IDX[faceIdx][3]]
                    };
                    // Set face color
                    for (int vertIdx = 0; vertIdx < NUM_VERT_PER_FACE; vertIdx++)
                    {
                        face[vertIdx].color.r = FACE_COLOR[faceIdx][0];
                        face[vertIdx].color.g = FACE_COLOR[faceIdx][1];
                        face[vertIdx].color.b = FACE_COLOR[faceIdx][2];
                    }

                    SDL_RenderGeometry( renderer, NULL, face, NUM_VERT_PER_FACE, triangleIndices, TRIANGLE_IDX_SIZE );
                }

                // Update screen
                SDL_RenderPresent( renderer );

                // Calculate frame time
                frameTime = SDL_GetTicksNS() - frameStart;
                // Test if frame time is less than the target frame time
                if ( frameTime < TARGET_FRAME_NS )
                {
                    // Sleep for the time difference
                    SDL_DelayNS( TARGET_FRAME_NS - frameTime );
                }

                angle += ANGLE_INC;
            }

        }
    }

    // Clean up
    SDL_DestroyWindow( window );
    SDL_DestroyRenderer( renderer );
    SDL_Quit();

    return 0;
}
