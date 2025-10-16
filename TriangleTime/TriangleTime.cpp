
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include "glm/glm.hpp"
#include "glm/gtc/matrix_transform.hpp"
#include "glm/gtc/type_ptr.hpp"

unsigned int CompileShader(unsigned int type, const std::string& source)
{
    //create a shader object of the specified type
    unsigned int id = glCreateShader(type);
    const char* src = source.c_str();
    //attach the source code to the shader and compile it
    glShaderSource(id, 1, &src, nullptr);
    glCompileShader(id);
    //Check for compilation errors
    int result;
    glGetShaderiv(id, GL_COMPILE_STATUS, &result);
    //1, the shader id we are interested in, 2 is the type 
    // of errors we are listening for, and 3 we want to store the error in the result variable
    if (result == GL_FALSE)
    {
        int length;
        glGetShaderiv(id, GL_INFO_LOG_LENGTH, &length);
        char* message = (char*)alloca(length * sizeof(char));

        glGetShaderInfoLog(id, length, &length, message);

        std::cout << "Failed to compile "
            << (type == GL_VERTEX_SHADER ? "Vertex" : "Fragment")
            << " shader!" << std::endl;
        std::cout << message << std::endl;

        glDeleteShader(id);
        return 0;
    }
    return id;
}

unsigned int CreateShader(const std::string& vertexShader, const std::string& fragmentShader)
{
    unsigned int program = glCreateProgram(); //create the shader program

    unsigned int vs = CompileShader(GL_VERTEX_SHADER, vertexShader); //compile both shaders
    unsigned int fs = CompileShader(GL_FRAGMENT_SHADER, fragmentShader);

    glAttachShader(program, vs); //add the shaders to the program
    glAttachShader(program, fs);

    glLinkProgram(program); //link and validate
    glValidateProgram(program);

    glDeleteShader(vs); //clean up individual shader objects
    glDeleteShader(fs);

    return program;
}




int main()
{

    //initalized glfw
    if (!glfwInit())
    {
        std::cerr << "Failed to init GLFW" << std::endl;
        return -1;
    }

    //######################################################################################
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    //###############################################################################

    GLFWwindow* window = glfwCreateWindow(960, 540, "Triangle Time", NULL, NULL);
    if (!window)
    {
        std::cerr << "Failed to create a GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }



    glfwMakeContextCurrent(window);

    //the problem   #########################################
    glewExperimental = GL_TRUE;
    GLenum err = glewInit();
    if (err != GLEW_OK)
    {
        std::cerr << "Failed to initialise GLEW: " << glewGetErrorString(err) << std::endl;
        glfwDestroyWindow(window);
        glfwTerminate();
        return -1;
    }


    //################################################################

    std::cout << "OpenGL Version: " << glGetString(GL_VERSION) << std::endl;
    std::cout << "Graphic card: " << glGetString(GL_RENDERER) << std::endl;


    //###########################################################################
    //enable v-sync
    glfwSwapInterval(1);


    //set the array of verticies

    float vertices[] =
    {
        // x     y      z         R      G     B   
        -0.5f, -0.5f, 0.0f,     1.0f, 0.0f, 0.0f,//bottom left vertex
         0.5f, -0.5f, 0.0f,     0.0f, 1.0f, 0.0f,//bottom right vertex
         0.5f,  0.5f, 0.0f,     0.0f, 0.0f, 1.0f, // top center vertex
        -0.5f,  0.5f, 0.0f,     1.0f, 1.0f, 0.0f //top -left corner- yellow
    };

    unsigned int indicies[] =
    {
        0, 1, 2,
        2, 3, 0
    };


    //implement the vertex buffer object VBO
    unsigned int VBO;
    glGenBuffers(1, &VBO); //simply generates a buffer id
    glBindBuffer(GL_ARRAY_BUFFER, VBO); //Bind as the active vertex buffer
    //upload the verticies array to the GPU
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);


    //Setup the Vertex Array Object VAO
    // will handles positions, colours, textures 
    unsigned int VAO;
    glGenVertexArrays(1, &VAO);
    glBindVertexArray(VAO);


    //configure the vertex attribute (Positions)
    //Location 0, 3 components of X, Y and Z values 
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0); //enable the vertex attribute 

    //configuring vertex attribute 1 - colour 
    //this will be location 1
    // stride of 6 multiplied by the size of float and it has an offset of 3 multiplied by the size of float
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3*sizeof(float)));
    glEnableVertexAttribArray(1); //enable the colour attribute 

 

    //////////////////////////////////////////////////////////////////////////////
    //vertex buffer object EBO IBO
    unsigned int EBO;
    glGenBuffers(1, &EBO);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    //upload our index data to the GPU 
    //GL STATIC DRAW as it allows to reuse verticies and avoid duplication 
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indicies), indicies, GL_STATIC_DRAW);


 


    std::string vertexShaderSourceCode =
        "#version 330 core \n"
        "layout (location = 0) in vec3 aPos; \n"
        "layout (location = 1) in vec3 aColour;\n" //comes in here 
        "out vec3 vertexColour;\n" //goes out here 
        "uniform mat4 u_MVP;\n"


        "void main()\n"
        "{\n"
        " gl_Position = u_MVP * vec4(aPos, 1.0f);\n"
        " vertexColour = aColour;\n"
        "}\n";


    std::string fragmentShaderSourceCode =
        "#version 330 core \n"

        "in vec3 vertexColour; \n"

        "out vec4 FragColor; \n"
        "void main()\n"
        "{\n"
        " FragColor = vec4(vertexColour, 1.0f);\n"
        "}\n";

    unsigned int shaderProgram = CreateShader(vertexShaderSourceCode, fragmentShaderSourceCode);

    int mvpLocation = glGetUniformLocation(shaderProgram, "u_MVP");
    if (mvpLocation == -1)
    {
        std::cout << "WArning:: Could not find the u_MVP uniform in the shader!" << std::endl;
    }

    float FOV = glm::radians(45.0f);
    float aspectRatio = 960.0f / 540.0f;
    float nearClippingPlane = 0.1f;
    float farClippingPlane = 100.0f;


    glm::mat4 projection = glm::perspective(FOV, aspectRatio, nearClippingPlane, farClippingPlane);


    //create the view matrix 

    glm::vec3 cameraPosition = glm::vec3(0.0f, 0.0f, 3.0f); //x y z 
    glm::vec3 lookAtPoint = glm::vec3(0.0f, 0.0f, 0.0f);
    glm::vec3 upVector = glm::vec3(0.0f, 1.0f, 0.0f);

    glm::mat4 view = glm::lookAt(cameraPosition, lookAtPoint, upVector);


    glClearColor(0.2f, 0.3f, 0.8f, 1.0f);

    while (!glfwWindowShouldClose(window))
    {
        glClear(GL_COLOR_BUFFER_BIT);

        float timeValue = glfwGetTime();

        glm::mat4 model = glm::mat4(1.0f);

        model = glm::rotate(model, timeValue, glm::vec3(0.0f, 0.0f, 1.0f));

        glm::mat4 mvp = projection * view * model;
        

        glUseProgram(shaderProgram);
        glUniformMatrix4fv(mvpLocation, 1, GL_FALSE, glm::value_ptr(mvp));
       

        glBindVertexArray(VAO);

        //glDrawArrays(GL_TRIANGLES, 0, 3);
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }


    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);


    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}