#include <iostream>
#include <string>
#define GLEW_STATIC 
#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "stb_easy_font.h"
#pragma warning(push)
#pragma warning(disable: 6262) 
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h" 
#pragma warning(pop) 


//  Window 
const unsigned int SCR_WIDTH = 800;
const unsigned int SCR_HEIGHT = 600;

//  Camera 
glm::vec3 cameraPos = glm::vec3(0.0f, 0.0f, 3.0f);
glm::vec3 cameraFront = glm::vec3(0.0f, 0.0f, -1.0f);
glm::vec3 cameraUp = glm::vec3(0.0f, 1.0f, 0.0f);

float yaw = -90.0f; 
float pitch = 0.0f;  

// Timing 
float deltaTime = 0.0f;
float lastFrame = 0.0f;

//  Target 
glm::vec3 cubePositions[100];
float targetTimer = 0.0f;
float targetTimeLimit = 3.0f;

//  Game 
int score = 0;
int misses = 0;
bool canShoot = true;
bool gameover = false;
int activeCubes = 1;
int maxCubes = 5;
bool cubeAlive[30];

// Text 
unsigned int textVAO = 0;
unsigned int textVBO = 0;
unsigned int textProgram = 0;


float shakeTimer = 0.0f;
float shakeStrength = 0.05f;

 
const char* vertexShaderSource = R"(
#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec2 aTexCoord;

out vec2 TexCoord;
uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main()
{
    gl_Position = projection * view * model * vec4(aPos, 1.0);
    TexCoord= aTexCoord;
}
)";

const char* textvertexsource = R"(
#version 330 core
layout(location = 0) in vec2 aPos;

uniform mat4 projection;
uniform mat4 model;
uniform vec3 textColor;

out vec3 fragColor;

void main() {
    fragColor = textColor;
    gl_Position = projection * model * vec4(aPos, 0.0, 1.0);
})";



const char* fragmentShaderSource = R"(
#version 330 core
out vec4 FragColor;
in vec2 TexCoord;

uniform vec3 color;
uniform sampler2D  grassTex;
uniform sampler2D  woodTex;
uniform int renderMode ;

void main()
{
    if (renderMode == 0)
    {
        FragColor = vec4(color, 1.0);
    }
    else if (renderMode == 1)
    {
        FragColor = texture(grassTex, TexCoord);
    }
    else 
    {
        FragColor = texture(woodTex, TexCoord);
    } 
}
)";


const char* textfragmentsource = R"(
#version 330 core
in vec3 fragColor;
out vec4 FragColor;

void main() {
    FragColor = vec4(fragColor, 1.0);
}
)";




//  utility
void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    glViewport(0, 0, width, height);
}

float randFloat(float min, float max)
{
    return min + static_cast<float>(rand()) / RAND_MAX * (max - min);
}

void spawnTargets()
{
    for (int i = 0; i < activeCubes; i++)
    {
        float x = randFloat(-10.0f, 10.0f);
        float y = randFloat(-0.5f, 1.0f);
        float z = randFloat(-25.0f, -8.0f);
        cubePositions[i] = glm::vec3(x, y, z);
        cubeAlive[i] = true;
    }
    targetTimer = targetTimeLimit;

}



void processInput(GLFWwindow* window)
{
    float cameraSpeed = 2.5f * deltaTime;

    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    
    if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS ||
        glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        yaw -= 60.0f * deltaTime;

    if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS ||
        glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        yaw += 60.0f * deltaTime;

    if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS ||
        glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        pitch += 30.0f * deltaTime;

    if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS ||
        glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
    {
        pitch -= 30.0f * deltaTime;
        if (pitch < 0.0f)
            pitch = 0.0f;
    }

    glm::vec3 front;
    front.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
    front.y = sin(glm::radians(pitch));
    front.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));

    cameraFront = glm::normalize(front);


    int spaceState = glfwGetKey(window, GLFW_KEY_SPACE);
    if (spaceState == GLFW_PRESS && canShoot)
    {
        canShoot = false;
        shakeTimer = 0.15f;
        for (int i = 0; i < activeCubes; i++)
        {
            glm::vec3 toTarget = glm::normalize(cubePositions[i] - cameraPos);
            float dotProduct = glm::dot(toTarget, cameraFront);

            float dist = glm::distance(cameraPos, cubePositions[i]);
            dist = glm::clamp(dist, 5.0f, 30.0f);
            float dynamicThreshold = 0.99f + (dist - 5.0f) * (0.007f / 25.0f);

            if (dotProduct > dynamicThreshold)

            {
                score++;
                cubeAlive[i] = false;
                cubePositions[i] = glm::vec3(9999.0f, 9999.0f, 9999.0f);
                break;
            }
        }

    }

    if (spaceState == GLFW_RELEASE)
    {
        canShoot = true;
    }
}


void updateGame()
{
    targetTimer -= deltaTime;
    activeCubes = 1 + (score / 5) * 1;
    activeCubes = std::min(activeCubes, maxCubes);
    if (targetTimer <= 0.0f)
    {
        for (int i = 0; i < activeCubes; i++)
        {
            if (cubeAlive[i])
                misses++;
            if (misses >= 5)
                gameover = true;
            
        }

        spawnTargets();
    }
}


void Restart(GLFWwindow* window) {
    if (glfwGetKey(window, GLFW_KEY_ENTER) == GLFW_PRESS) {
        gameover = false;
        spawnTargets();
        score = 0;
        misses = 0;
        canShoot = true;
        shakeTimer = 0.0f;
        int activeCubes = 1;

    }
}


void RenderText(const char* text, float x, float y, float r, float g, float b, int screenWidth, int screenHeight)
{
    char buffer[99999];

    int num_quads = stb_easy_font_print(x, y,(char*)text,NULL,buffer,sizeof(buffer));

    glm::mat4 ortho = glm::ortho(
        0.0f, (float)screenWidth,
        (float)screenHeight, 0.0f
    );

    glUseProgram(textProgram);

    int projLoc = glGetUniformLocation(textProgram, "projection");
    int colorLoc = glGetUniformLocation(textProgram, "textColor");

    glUniformMatrix4fv(projLoc, 1, GL_FALSE, glm::value_ptr(ortho));
    glUniform3f(colorLoc, r, g, b);

    glBindVertexArray(textVAO);
    glBindBuffer(GL_ARRAY_BUFFER, textVBO);

    glBufferSubData(GL_ARRAY_BUFFER, 0, num_quads * 4 * 16, buffer);


    glDisable(GL_DEPTH_TEST);

    glDrawArrays(GL_QUADS, 0, num_quads * 4);

    glEnable(GL_DEPTH_TEST);

    glBindVertexArray(0);
}








int main()
{
    std::srand(static_cast<unsigned int>(std::time(nullptr)));

    // GLFW 
    if (!glfwInit())
    {
        std::cout << "Failed to init GLFW\n";
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_COMPAT_PROFILE);

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Simple Gun Game", nullptr, nullptr);
    if (!window)
    {
        std::cout << "Failed to create GLFW window\n";
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

    //  GLEW
    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK)
    {
        std::cout << "Failed to initialize GLEW\n";
        glfwTerminate();
        return -1;
    }

    glViewport(0, 0, SCR_WIDTH, SCR_HEIGHT);

    glEnable(GL_DEPTH_TEST);


    unsigned int vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &vertexShaderSource, nullptr);
    glCompileShader(vertexShader);

    unsigned int fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentShaderSource, nullptr);
    glCompileShader(fragmentShader);


    unsigned int shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);



    unsigned int TvertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(TvertexShader, 1, &textvertexsource, nullptr);
    glCompileShader(TvertexShader);

    unsigned int TfragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(TfragmentShader, 1, &textfragmentsource, nullptr);
    glCompileShader(TfragmentShader);


    textProgram = glCreateProgram();
    glAttachShader(textProgram, TvertexShader);
    glAttachShader(textProgram, TfragmentShader);
    glLinkProgram(textProgram);


    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);
    glDeleteShader(TvertexShader);
    glDeleteShader(TfragmentShader);
   

    float vertices[] = {
        
        -0.5f, -0.5f, -0.5f,        0.0f, 0.0f,
         0.5f, -0.5f, -0.5f,        1.0f, 0.0f,
         0.5f,  0.5f, -0.5f,        1.0f, 1.0f,
         0.5f,  0.5f, -0.5f,        1.0f, 1.0f,
        -0.5f,  0.5f, -0.5f,        0.0f, 1.0f,
        -0.5f, -0.5f, -0.5f,        0.0f, 0.0f,

        -0.5f, -0.5f,  0.5f,        0.0f, 0.0f,
         0.5f, -0.5f,  0.5f,        1.0f, 0.0f,
         0.5f,  0.5f,  0.5f,        1.0f, 1.0f,
         0.5f,  0.5f,  0.5f,        1.0f, 1.0f,
        -0.5f,  0.5f,  0.5f,        0.0f, 1.0f,
        -0.5f, -0.5f,  0.5f,        0.0f, 0.0f,

        -0.5f,  0.5f,  0.5f,        0.0f, 1.0f,
        -0.5f,  0.5f, -0.5f,        1.0f, 1.0f,
        -0.5f, -0.5f, -0.5f,        1.0f, 0.0f,
        -0.5f, -0.5f, -0.5f,        1.0f, 0.0f,
        -0.5f, -0.5f,  0.5f,        0.0f, 0.0f,
        -0.5f,  0.5f,  0.5f,        0.0f, 1.0f,

         0.5f,  0.5f,  0.5f,        0.0f, 1.0f,
         0.5f,  0.5f, -0.5f,        1.0f, 1.0f,
         0.5f, -0.5f, -0.5f,        1.0f, 0.0f,
         0.5f, -0.5f, -0.5f,        1.0f, 0.0f,
         0.5f, -0.5f,  0.5f,        0.0f, 0.0f,
         0.5f,  0.5f,  0.5f,        0.0f, 1.0f,

        -0.5f, -0.5f, -0.5f,        0.0f, 0.0f,
         0.5f, -0.5f, -0.5f,        1.0f, 0.0f,
         0.5f, -0.5f,  0.5f,        1.0f, 1.0f,
         0.5f, -0.5f,  0.5f,        1.0f, 1.0f,
        -0.5f, -0.5f,  0.5f,        0.0f, 1.0f,
        -0.5f, -0.5f, -0.5f,        0.0f, 0.0f,

        -0.5f,  0.5f, -0.5f,        0.0f, 0.0f,
         0.5f,  0.5f, -0.5f,        1.0f, 0.0f,
         0.5f,  0.5f,  0.5f,        1.0f, 1.0f,
         0.5f,  0.5f,  0.5f,        1.0f, 1.0f,
        -0.5f,  0.5f,  0.5f,        0.0f, 1.0f,
        -0.5f,  0.5f, -0.5f,        0.0f, 0.0f,
    };


    float groundVertices[] = {
                  
        -0.5f, 0.0f, -0.5f,     0.0f , 0.0f,
         0.5f, 0.0f, -0.5f,     10.0f , 0.0f,
         0.5f, 0.0f,  0.5f,     10.0f , 10.0f,

        -0.5f, 0.0f, -0.5f,     0.0f , 0.0f,
         0.5f, 0.0f,  0.5f,     10.0f , 10.0f,
        -0.5f, 0.0f,  0.5f,     0.0f , 10.0f,
    };

    float crossVertices[] = {
        
        0.0f, -5.0f,
        0.0f, 5.0f,

        
       -5.0f, 0.0f,
        5.0f, 0.0f
    };
    


    unsigned int VAO, VBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);

    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindVertexArray(0);



    glGenVertexArrays(1, &textVAO);
    glGenBuffers(1, &textVBO);

    glBindVertexArray(textVAO);
    glBindBuffer(GL_ARRAY_BUFFER, textVBO);
    glBufferData(GL_ARRAY_BUFFER, 1000000, NULL, GL_DYNAMIC_DRAW); 

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 16, (void*)0);
    glEnableVertexAttribArray(0);

    glBindVertexArray(0);



    unsigned int crossVAO, crossVBO;
    glGenVertexArrays(1, &crossVAO);
    glGenBuffers(1, &crossVBO);

    glBindVertexArray(crossVAO);
    glBindBuffer(GL_ARRAY_BUFFER, crossVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(crossVertices), crossVertices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glBindVertexArray(0);



    unsigned int groundVAO, groundVBO;
    glGenVertexArrays(1, &groundVAO);
    glGenBuffers(1, &groundVBO);

    glBindVertexArray(groundVAO);
    glBindBuffer(GL_ARRAY_BUFFER, groundVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(groundVertices), groundVertices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3*sizeof(float)));
    glEnableVertexAttribArray(1);
    glBindVertexArray(0);




    unsigned int grasstextur;
    stbi_set_flip_vertically_on_load(true);

    glGenTextures(1,&grasstextur);
    glBindTexture(GL_TEXTURE_2D, grasstextur);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);


    int width, height, nrChannels;
    unsigned char* data = stbi_load("Assets/ground_texture.jpg", &width, &height, &nrChannels, 0);
    if (data) {
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D); 
    }
    stbi_image_free(data);




    unsigned int woodtextur;
    stbi_set_flip_vertically_on_load(true);

    glGenTextures(1, &woodtextur);
    glBindTexture(GL_TEXTURE_2D, woodtextur);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);


    
    data = stbi_load("Assets/wood.png", &width, &height, &nrChannels, 0);
    if (data) {
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D); 
    }
    stbi_image_free(data);

    

    glUseProgram(shaderProgram);
    glUniform1i(glGetUniformLocation(shaderProgram, "grassTex"), 0);
    glUniform1i(glGetUniformLocation(shaderProgram, "woodTex"), 1);
    

    spawnTargets();


    while (!glfwWindowShouldClose(window))
    {
        float currentFrame = glfwGetTime();
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;



        if (!gameover) {

        processInput(window);
            updateGame();
        }

        glm::vec3 cameraShakeOffset(0.0f);

        if (shakeTimer > 0.0f)
        {
            shakeTimer -= deltaTime;

            cameraShakeOffset.x = ((rand() % 100) / 100.0f - 0.5f) * shakeStrength;
            cameraShakeOffset.y = ((rand() % 100) / 100.0f - 0.5f) * shakeStrength;
        }

        Restart(window);

        glClearColor(0.247f, 0.635f, 0.878f,1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);


        glUseProgram(shaderProgram);


        int modelLoc = glGetUniformLocation(shaderProgram, "model");
        int viewLoc = glGetUniformLocation(shaderProgram, "view");
        int projLoc = glGetUniformLocation(shaderProgram, "projection");
        int colorLoc = glGetUniformLocation(shaderProgram, "color");
        int modeloca = glGetUniformLocation(shaderProgram, "renderMode");
        
        glm::mat4 projection = glm::
            perspective(glm::radians(45.0f), (float)SCR_WIDTH / (float)SCR_HEIGHT, 0.1f, 100.0f);

        
        glm::mat4 view = glm::lookAt(cameraPos + cameraShakeOffset,cameraPos + cameraFront + cameraShakeOffset
            ,cameraUp);
        
        

        glUniformMatrix4fv(projLoc, 1, GL_FALSE, glm::value_ptr(projection));


        //ground
        glBindVertexArray(groundVAO);
        glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
        glm::mat4 ground = glm::mat4(1.0f);
        ground = glm::translate(ground, glm::vec3(cameraPos.x, -1.0f, cameraPos.z));
        ground = glm::scale(ground, glm::vec3(100.0f, 0.001f, 100.0f));
        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(ground));
        glUniform1i(modeloca, 1);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, grasstextur);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        glBindVertexArray(0);

        //TARGET 
        glBindVertexArray(VAO);
        glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
        for (int i = 0; i < activeCubes; i++)
        {
            glm::mat4 model = glm::mat4(1.0f);
            model = glm::translate(model, cubePositions[i]);
            glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));
            glUniform1i(modeloca, 2);
            glActiveTexture(GL_TEXTURE1);
            glBindTexture(GL_TEXTURE_2D, woodtextur);
            glDrawArrays(GL_TRIANGLES, 0, 36);
        }

        //  gun 
        glm::mat4 gunView = glm::mat4(1.0f); 
        glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(gunView));

        // BARREL 
        glm::mat4 barrel = glm::mat4(1.0f);
        barrel = glm::translate(barrel, glm::vec3(0.0f, -0.35f, -2.0f));
        barrel = glm::scale(barrel, glm::vec3(0.15f, 0.15f, 1.0f));
        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(barrel));
        glUniform1i(modeloca, 0);
        glUniform3f(colorLoc, 0.459f, 0.459f, 0.447f);
        glDrawArrays(GL_TRIANGLES, 0, 36);

        // HANDLE
        glm::mat4 handle = glm::mat4(1.0f);
        handle = glm::translate(handle, glm::vec3(0.0f, -0.55f, -1.8f));
        handle = glm::rotate(handle, glm::radians(25.0f), glm::vec3(1, 0, 0));
        handle = glm::scale(handle, glm::vec3(0.15f, 0.4f, 0.15f));
        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(handle));
        glUniform1i(modeloca, 0);
        glUniform3f(colorLoc, 0.278f, 0.278f, 0.275f);
        glDrawArrays(GL_TRIANGLES, 0, 36);


        // crosshair
        glUseProgram(textProgram);
        glm::mat4 ortho = glm::ortho(0.0f, (float)SCR_WIDTH, (float)SCR_HEIGHT, 0.0f);
        int projLoca = glGetUniformLocation(textProgram, "projection");
        glUniformMatrix4fv(projLoca, 1, GL_FALSE, glm::value_ptr(ortho));
        int colorLoca = glGetUniformLocation(textProgram, "textColor");
        glUniform3f(colorLoca, 1.0f, 1.0f, 1.0f);
        int modelLoca = glGetUniformLocation(textProgram, "model");
        glDisable(GL_DEPTH_TEST);
        glBindVertexArray(crossVAO);
        glm::mat4 model = glm::mat4(1.0f);
        model = glm::translate(model, glm::vec3(SCR_WIDTH / 2, SCR_HEIGHT / 2, 0));
        model = glm::scale(model, glm::vec3(2.0f, 2.0f, 1.0f)); 
        glUniformMatrix4fv(modelLoca, 1, GL_FALSE, glm::value_ptr(model));
        glDrawArrays(GL_LINES, 0, 4);
        glEnable(GL_DEPTH_TEST);



        //text
        model = glm::mat4(1.0f);
        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));

        std::string scoreText = "Score: " + std::to_string(score);
        std::string missText = "Misses: " + std::to_string(misses);

        RenderText(scoreText.c_str(), 20, 40, 1, 1, 1, SCR_WIDTH, SCR_HEIGHT);
        RenderText(missText.c_str(), 20, 80, 1, 0.3f, 0.3f, SCR_WIDTH, SCR_HEIGHT);
        if (gameover) {
        RenderText("GAME OVER", SCR_WIDTH * 0.5f - 28.0f, SCR_HEIGHT * 0.5f - 20.0f, 1.0f, 0.0f, 0.0f, SCR_WIDTH, SCR_HEIGHT);
            


    }


        glfwSwapBuffers(window);
        glfwPollEvents();
    }


    glfwTerminate();
    return 0;
}
