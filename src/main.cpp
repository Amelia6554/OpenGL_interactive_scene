// dear imgui: standalone example application for GLFW + OpenGL 3, using programmable pipeline
// If you are new to dear imgui, see examples/README.txt and documentation at the top of imgui.cpp.
// (GLFW is a cross-platform general purpose library for handling windows, inputs, OpenGL/Vulkan graphics context creation, etc.)
// IMGUI
#include "imgui.h"
#include "imgui_impl/imgui_impl_glfw.h"
#include "imgui_impl/imgui_impl_opengl3.h"
#include <cstdio>

// GLAD
#include <glad/glad.h>  // Initialize with gladLoadGL()

// GLFW
#include <GLFW/glfw3.h> // Include glfw3.h after our OpenGL definitions
#include <spdlog/spdlog.h>

// GLM
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

// ASSIMP
#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

// STB_IMAGE
#include "stb_image.h"

// C++ CLASES
#include <ctime>   // Do funkcji time()
#include <cstdlib> // Do funkcji rand() i srand()

// OPENGL CLASSES
#include "Shader.h"
#include "Camera.h"
#include "SceneNode.h"
#include "Model.h"

static void glfw_error_callback(int error, const char *description) {
    fprintf(stderr, "Glfw Error %d: %s\n", error, description);
}

bool init();

void init_imgui();

void input();

void update();

void render();

void imgui_begin();

void imgui_render();

void imgui_end();

void end_frame();

//movement
void mouse_callback(GLFWwindow *window, double xpos, double ypos);

void scroll_callback(GLFWwindow *window, double xoffset, double yoffset);

void key_callback(GLFWwindow *window, int key, int scancode, int action, int mods);

//deltaTime
void calculateDeltaTime();

void buildTank();

//===================Consts===================
constexpr int32_t WINDOW_WIDTH = 1920;
constexpr int32_t WINDOW_HEIGHT = 1080;

GLFWwindow *window = nullptr;

// Change these to lower GL version like 4.5 if GL 4.6 can't be initialized on your machine
const char *glsl_version = "#version 460";
constexpr int32_t GL_VERSION_MAJOR = 4;
constexpr int32_t GL_VERSION_MINOR = 6;

ImVec4 clear_color = ImVec4(0.45f, 0.55f, 0.60f, 1.00f);

//===================Settings===================
// Rozmiar siatki domków
const int gridSizeX = 10;
const int gridSizeZ = 10;
float spacing = 10.0f; // Odstępy między domkami

// Ustawienia Czołgu
// Globalne zmienne
Model* tankModel = nullptr;
float tankSpeed = 0.0f;
float tankRotationSpeed = 0.0f;
const float TANK_MAX_SPEED = 15.0f;
const float TANK_ROT_SPEED = 60.0f;
float turretYaw = 0.0f;   // obrót wieżyczki lewo–prawo
//float barrelPitch = 0.0f;   // podniesienie lufy góra–dół
float trackUVOffset = 0.0f;

float mouseSensitivity = 0.05f;

// Ograniczenia lufy
float minPitch = -10.0f;
float maxPitch = 10.0f;


//===================OpenGL===================
//camera
Camera camera(glm::vec3(0.0f, 0.0f, 10.0f)); // Startowa pozycja kamery
bool firstMouse = true;
float lastX = WINDOW_WIDTH / 2.0f;
float lastY = WINDOW_HEIGHT / 2.0f;

//modes
enum AppMode {
    GUI, FREE_CAMERA, TANK_CONTROL
};
AppMode currentMode = GUI;
bool pointLightAnimate = true; // Checkbox: czy animować latające światło

//obiekty sceny - Shadery
Shader *objectShader = nullptr;
Shader *lightSourceShader = nullptr;
Shader *skyBoxShader = nullptr;

//VBO, VAO dla geometrii
unsigned int wallsVBO, wallsVAO; // Kostka (ściany)
unsigned int lightSourceVAO;     // Kostka (wizualizacja światła)
unsigned int roofVAO, roofVBO;   // Piramida (dach)
unsigned int floorVAO, floorVBO; // Płaszczyzna (podłoga)
unsigned int skyboxVAO, skyboxVBO; //Kostka (Skybox)
unsigned int tankVAO;


// --- INSTANCJONOWANIE (Optymalizacja) ---
// Bufory instancji przechowują macierze transformacji dla każdego domku
unsigned int instanceVBO;      // VBO dla ścian
unsigned int roofInstanceVBO;  // VBO dla dachów
unsigned int amountOfHouses;   // Całkowita liczba domków (X * Z)
std::vector<glm::mat4> modelMatrices; // Macierze ścian w RAM
std::vector<glm::mat4> roofMatrices;  // Macierze dachów w RAM


// --- GRAF SCENY (Scene Graph) ---
// Węzły hierarchii - dzięki temu transformacja rodzica wpływa na dzieci
SceneNode *root;
SceneNode *domkiNode; // Grupa trzymająca wszystkie domki
SceneNode *floorNode;
SceneNode *sunNode;         // Węzeł dla słońca
SceneNode *pointLightNode;  // Węzeł dla latającej kulki
std::vector<SceneNode *> spotLightNodes; // Węzły reflektorów
std::vector<SceneNode *> domkiNodes; // Lista wskaźników do łatwego dostępu
std::vector<SceneNode *> dachNodes;


// Tekstury (Diffuse + Specular dla Blinn-Phong)
unsigned int diffuseMapWalls;
unsigned int diffuseMapRoof;
unsigned int diffuseMapFloor;
unsigned int diffuseMapTank;
unsigned int specularMapWalls;
unsigned int specularMapRoof;
unsigned int specularMapFloor;
unsigned int cubemapTexture;

// timing
float deltaTime = 0.0f;
float lastFrame = 0.0f;

// lighting
// --- 1. ŚWIATŁO KIERUNKOWE (Słońce) ---
glm::vec3 dirLightDirection = glm::vec3(-0.2f, -1.0f, -0.3f);
glm::vec3 dirLightColor = glm::vec3(1.0f, 1.0f, 1.0f);
bool dirLightOn = true;

// --- 2. ŚWIATŁO PUNKTOWE (Latająca kulka) ---
glm::vec3 pointLightPos = glm::vec3(0.0f, 1.0f, 0.0f);
glm::vec3 pointLightColor = glm::vec3(1.0f, 1.0f, 1.0f);
bool pointLightOn = true;

// --- 3. REFLEKTORY (Dwa niezależne spoty) ---
struct SpotLightSettings {
    glm::vec3 position;
    glm::vec3 direction;
    glm::vec3 color;
    bool isOn;
};

// Konfiguracja reflektorów - ustawione tak, aby oświetlały dwa różne domki
SpotLightSettings spotLights[2] = {
        // Reflektor 1 (Biały) - oświetla ścianę domku
        {
                glm::vec3(-6.4f, 3.2f, 10.7f),
                glm::vec3(0.9f, -1.0f, 1.0f),
                glm::vec3(1.0f, 1.0f, 1.0f),
                true
        },
        // Reflektor 2 (Niebieski) - oświetla dach innego domku
        {
                glm::vec3(15.2f, 7.8f, 5.3f),
                glm::vec3(0.0f, -1.0f, 0.0f),
                glm::vec3(0.5f, 0.8f, 1.0f),
                true
        }
};

// --- CZOŁG (Scene Graph) ---
SceneNode *tankBaseNode = nullptr;   // Korpus (Rodzic)
SceneNode *tankTurretNode = nullptr; // Wieżyczka (Dziecko korpusu)
SceneNode *tankBarrelNode = nullptr; // Lufa (Dziecko wieżyczki)
std::vector<SceneNode *> tankWheels;  // Koła (Dzieci korpusu)

//===================main loop===================
int main(int, char **) {
    if (!init()) {
        spdlog::error("Failed to initialize project!");
        return EXIT_FAILURE;
    }
    spdlog::info("Initialized project.");

    init_imgui();
    spdlog::info("Initialized ImGui.");

    // Główna pętla programu
    while (!glfwWindowShouldClose(window)) {

        calculateDeltaTime();

        // Obsługa wejścia (klawiatura/mysz)
        input();

        // Logika gry / aktualizacja pozycji
        update();

        // Rysowanie sceny
        render();

        // Rysowanie GUI
        imgui_begin();
        imgui_render();
        imgui_end();

        end_frame();
    }

    // Sprzątanie po zamknięciu
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;
}

//===================Functions form loop===================

void input() {
    if (currentMode == GUI) return;

    if (currentMode == FREE_CAMERA) {
        // Standardowa eksploracja sceny
        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) camera.ProcessKeyboard(FORWARD, deltaTime);
        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) camera.ProcessKeyboard(BACKWARD, deltaTime);
        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) camera.ProcessKeyboard(LEFT, deltaTime);
        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) camera.ProcessKeyboard(RIGHT, deltaTime);


        // Ruch góra/dół
        if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS) camera.ProcessKeyboard(UP, deltaTime); // Spacja - Góra
        if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS)
            camera.ProcessKeyboard(DOWN, deltaTime); // Lewy Shift - Dół



    } else if (currentMode == TANK_CONTROL) {
        // Sterowanie czołgiem tymi samymi klawiszami
        tankSpeed = 0.0f;
        tankRotationSpeed = 0.0f;

        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) tankSpeed = TANK_MAX_SPEED;
        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) tankSpeed = -TANK_MAX_SPEED;
        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) tankRotationSpeed = TANK_ROT_SPEED;
        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) tankRotationSpeed = -TANK_ROT_SPEED;
    }
}

void update() {
    float time = glfwGetTime();
    float radius = 10.0f;
    float speed = 1.0f;

    // --- ANIMACJA ŚWIATŁA W GRAFIE ---
    // Aktualizujemy pozycję w węźle grafu, a updateGlobal() przeliczy macierz
    if (pointLightNode && pointLightAnimate) {
        pointLightNode->Position.x = sin(time * speed) * radius;
        pointLightNode->Position.z = cos(time * speed) * radius;
        pointLightNode->updateLocalTransform();
    }

    // Słońce podąża za kierunkiem (wizualizacja)
    if (sunNode) {
        sunNode->Position = -glm::normalize(dirLightDirection) * 20.0f;
        sunNode->updateLocalTransform();
    }


    if (currentMode == TANK_CONTROL && tankBaseNode) {
        // =========================
        // 1. RUCH I OBRÓT CZOŁGU
        // =========================
            // Ruch czołgu
            tankBaseNode->Rotation.y += tankRotationSpeed * deltaTime;
            float angleRad = glm::radians(tankBaseNode->Rotation.y);
            tankBaseNode->Position.x += tankSpeed * sin(angleRad) * deltaTime;
            tankBaseNode->Position.z += tankSpeed * cos(angleRad) * deltaTime;

            bool isMoving = (std::abs(tankSpeed) > 0.1f || std::abs(tankRotationSpeed) > 0.1f);

            if (isMoving) {
                // 1. TEKSTURA GĄSIENIC
                trackUVOffset -= tankSpeed * deltaTime * 0.05f;
                if (trackUVOffset > 1.0f) trackUVOffset -= 1.0f;
                if (trackUVOffset < 0.0f) trackUVOffset += 1.0f;

                // 2. KOŁA
                static float wheelRotation = 0.0f;
                wheelRotation += tankSpeed * 50.0f * deltaTime;

//                for (auto wheel : trackWheels) {
//                    wheel->Rotation.x = wheelRotation;
//                    wheel->updateLocalTransform();
//                }
            }

            tankBaseNode->updateLocalTransform();

        // =========================
        // 2. SZTYWNA KAMERA FOLLOW
        // =========================

        tankTurretNode->Rotation.y = turretYaw;
         // Dodaj to PRZED ustawieniem Rotation.x
        //tankBarrelNode->Rotation.x = barrelPitch;  // barrelPitch to wartość którą kontrolujesz

        tankTurretNode->updateLocalTransform();
        tankBarrelNode->updateLocalTransform();

        // Wektor kierunku wieżyczki (nie korpusu!)
        float turretYawRad = glm::radians(tankBaseNode->Rotation.y + tankTurretNode->Rotation.y);
        glm::vec3 turretBack(
                -sin(turretYawRad),  // minus = do tyłu
                0.0f,
                -cos(turretYawRad)
        );

        float distance = 20.0f;  // bliżej
        float height = 5.0f;    // wyżej

// Pozycja wieżyczki w świecie (korpus + offset wysokości wieżyczki)
        glm::vec3 turretWorldPos = tankBaseNode->Position + glm::vec3(0.0f, 1.5f, 0.0f);
// ^ dostosuj 1.5f do wysokości twojej wieżyczki

// Kamera zawsze za wieżyczką (nie za korpusem!)
        camera.Position = turretWorldPos + turretBack * distance + glm::vec3(0.0f, height, 0.0f);

// Pitch lufy
        float pitchRad = glm::radians(tankBarrelNode->Rotation.x);

// Wektor kierunku strzału lufy w świecie
        glm::vec3 barrelForward(
                sin(turretYawRad) * cos(pitchRad), // X
                sin(pitchRad),                     // Y
                cos(turretYawRad) * cos(pitchRad)  // Z
        );

// Pozycja wylotu lufy w świecie
        glm::vec3 barrelWorldPos = turretWorldPos + barrelForward * 2.0f;
// ^ 2.0f = długość lufy, dostosuj do modelu

        glm::vec3 lookTarget = barrelWorldPos + barrelForward * 50.0f;
        //glm::vec3 desiredFront = glm::normalize(lookTarget - camera.Position);
        //camera.Front = glm::normalize(glm::mix(camera.Front, desiredFront, 0.15f));
        camera.Front = glm::normalize(lookTarget - camera.Position);
        //camera.Front = glm::normalize(glm::mix(camera.Front, lookTarget, 0.15f));
        camera.Right = glm::normalize(glm::cross(camera.Front, glm::vec3(0.0f, 1.0f, 0.0f)));
        camera.Up = glm::normalize(glm::cross(camera.Right, camera.Front));

//// Wieżyczka obraca się tylko wokół osi Y (lokalnie!)
//        tankTurretNode->Rotation.y = turretYaw;
//
//// Lufa podnosi się tylko wokół osi X (lokalnie!)
//        tankBarrelNode->Rotation.x = barrelPitch;
//
//        tankTurretNode->updateLocalTransform();
//        tankBarrelNode->updateLocalTransform();
    }


    // Aktualizujemy CAŁY GRAF SCENY
    if (root) root->updateGlobal();

}

void render() {
    glClearColor(clear_color.x, clear_color.y, clear_color.z, clear_color.w);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // ==============================================
    // === KONFIGURACJA SHADERA OBIEKTÓW ===
    // ==============================================
    objectShader->use();
    objectShader->setVec3("viewPos", camera.Position);
    objectShader->setFloat("material.shininess", 32.0f); // Parametr dla Blinn-Phong

    // === 1. ŚWIATŁO KIERUNKOWE ===
    objectShader->setVec3("dirLight.direction", dirLightDirection);
    // Jeśli wyłączone -> kolor czarny (0,0,0)
    glm::vec3 dirColorFinal = dirLightOn ? dirLightColor : glm::vec3(0.0f);
    objectShader->setVec3("dirLight.ambient", dirColorFinal * 0.3f);
    objectShader->setVec3("dirLight.diffuse", dirColorFinal * 0.8f);
    objectShader->setVec3("dirLight.specular", dirColorFinal * 1.0f);

    // === 2. ŚWIATŁO PUNKTOWE ===
    // Pobieramy aktualną pozycję z grafu sceny (globalTransform)
    glm::vec3 worldPosPoint = glm::vec3(pointLightNode->globalTransform[3]);
    objectShader->setVec3("pointLights[0].position", worldPosPoint);

    glm::vec3 pointColorFinal = pointLightOn ? pointLightColor : glm::vec3(0.0f);
    objectShader->setVec3("pointLights[0].ambient", pointColorFinal * 0.1f);
    objectShader->setVec3("pointLights[0].diffuse", pointColorFinal * 0.8f);
    objectShader->setVec3("pointLights[0].specular", pointColorFinal * 1.0f);

    // Tłumienie (Attenuation)
    objectShader->setFloat("pointLights[0].constant", 1.0f);
    objectShader->setFloat("pointLights[0].linear", 0.09f);
    objectShader->setFloat("pointLights[0].quadratic", 0.032f);

    // === 3. REFLEKTORY (2 sztuki) ===
    for (int i = 0; i < 2; i++) {
        // Pozycja z grafu sceny
        glm::vec3 worldPosSpot = glm::vec3(spotLightNodes[i]->globalTransform[3]);

        std::string number = std::to_string(i);
        objectShader->setVec3("spotLights[" + number + "].position", worldPosSpot);
        objectShader->setVec3("spotLights[" + number + "].direction", spotLights[i].direction);

        glm::vec3 spotColorFinal = spotLights[i].isOn ? spotLights[i].color : glm::vec3(0.0f);
        objectShader->setVec3("spotLights[" + number + "].ambient", spotColorFinal * 0.1f);
        objectShader->setVec3("spotLights[" + number + "].diffuse", spotColorFinal * 1.0f);
        objectShader->setVec3("spotLights[" + number + "].specular", spotColorFinal * 1.0f);

        // Parametry tłumienia i kąta świecenia (CutOff)
        objectShader->setFloat("spotLights[" + number + "].constant", 1.0f);
        objectShader->setFloat("spotLights[" + number + "].linear", 0.09f);
        objectShader->setFloat("spotLights[" + number + "].quadratic", 0.032f);
        objectShader->setFloat("spotLights[" + number + "].cutOff", glm::cos(glm::radians(12.5f)));
        objectShader->setFloat("spotLights[" + number + "].outerCutOff", glm::cos(glm::radians(15.0f)));
    }

    // === MACIERZE WIDOKU ===
    glm::mat4 projection = glm::perspective(glm::radians(camera.Zoom),
                                            (float) WINDOW_WIDTH / (float) WINDOW_HEIGHT,
                                            0.1f, 500.0f); // Far plane 500.0f żeby widzieć całą siatkę
    glm::mat4 view = camera.GetViewMatrix();
    objectShader->setMat4("projection", projection);
    objectShader->setMat4("view", view);


//    // ==============================================
//    // === RYSOWANIE CZOŁGU ===
//    // ==============================================
//
//    // !!! TUTAJ BYŁ BRAKUJĄCY ELEMENT !!!
//    objectShader->use();
//    // Musimy ponownie aktywować główny shader, bo przed chwilą aktywny był Skybox!
//
//    // Opcjonalnie: Ponieważ zmieniliśmy shader, warto upewnić się,
//    // że macierze View/Projection są aktualne (choć zazwyczaj pamięta stan):
//    objectShader->setMat4("projection", projection);
//    objectShader->setMat4("view", view);
//
//    // Wyłączamy instancjonowanie, bo czołg to pojedyncze obiekty
//    objectShader->setBool("isInstanced", false);
//
//    glBindVertexArray(tankVAO);
//    // Możesz tu podpiąć inną teksturę dla czołgu, jeśli załadujesz np. "metal.jpg"
//    glActiveTexture(GL_TEXTURE0);
//    glBindTexture(GL_TEXTURE_2D, diffuseMapTank); // Na razie tekstura kontenera
//
//    if (tankBaseNode) {
//        // 1. Rysuj Korpus
//        objectShader->setMat4("model", tankBaseNode->globalTransform);
//        glDrawArrays(GL_TRIANGLES, 0, 36);
//
//        // 2. Rysuj Wieżyczkę
//        objectShader->setMat4("model", tankTurretNode->globalTransform);
//        glDrawArrays(GL_TRIANGLES, 0, 36);
//
//        // 3. Rysuj Lufę
//        objectShader->setMat4("model", tankBarrelNode->globalTransform);
//        glDrawArrays(GL_TRIANGLES, 0, 36);
//
//        glBindTexture(GL_TEXTURE_2D, diffuseMapWalls);
//
//        // 4. Rysuj Koła
//        for (auto wheel: tankWheels) {
//            objectShader->setMat4("model", wheel->globalTransform);
//            glDrawArrays(GL_TRIANGLES, 0, 36);
//        }
//    }

// ==============================================
// === RYSOWANIE CZOŁGU ===
// ==============================================

//    if (tankBaseNode && tankModel) {
//        objectShader->use();
//        objectShader->setBool("isInstanced", false);
//        objectShader->setMat4("projection", projection);
//        objectShader->setMat4("view", view);
//
//        glActiveTexture(GL_TEXTURE0);
//        glBindTexture(GL_TEXTURE_2D, diffuseMapTank);
//
//        // ==========================================
//        // RYSOWANIE WEDŁUG NAZW
//        // ==========================================
//
//        for (size_t i = 0; i < tankModel->meshes.size(); i++) {
//            std::string name = tankModel->meshNames[i];
//
//            // WIEŻYCZKA - zawiera "Turret"
//            if (name.find("Turret") != std::string::npos) {
//                objectShader->setMat4("model", tankTurretNode->globalTransform);
//                tankModel->meshes[i].Draw(*objectShader);
//            }
//                // LUFA - zawiera "Barrel" lub "Gun"
//            else if (name.find("Barrel") != std::string::npos ||
//                     name.find("Gun") != std::string::npos ||
//                     name.find("Cannon") != std::string::npos) {
//                objectShader->setMat4("model", tankBarrelNode->globalTransform);
//                tankModel->meshes[i].Draw(*objectShader);
//            }
//                // KOŁA - zawiera "Wheel" lub "Track"
//            else if (name.find("Wheel") != std::string::npos ||
//                     name.find("Track") != std::string::npos) {
//                objectShader->setMat4("model", tankBaseNode->globalTransform);
//                tankModel->meshes[i].Draw(*objectShader);
//            }
//                // KORPUS - wszystko inne
//            else {
//                objectShader->setMat4("model", tankBaseNode->globalTransform);
//                tankModel->meshes[i].Draw(*objectShader);
//            }
//        }
//    }

    if (tankBaseNode && tankModel) {
        objectShader->use();
        objectShader->setBool("isInstanced", false);
        objectShader->setMat4("projection", projection);
        objectShader->setMat4("view", view);

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, diffuseMapTank);

        for (size_t i = 0; i < tankModel->meshes.size(); i++) {
            std::string name = tankModel->meshNames[i];

            // Sprawdź czy to gąsienice
            bool isTrack = (name.find("Track") != std::string::npos ||
                            name.find("track") != std::string::npos);

            // WŁĄCZ ANIMACJĘ DLA GĄSIENIC
            objectShader->setBool("isTrack", isTrack);
            if (isTrack) {
                objectShader->setFloat("trackUVOffset", trackUVOffset);
            }

            // ==========================================
            // POPRAWIONE PRZYPISYWANIE TRANSFORMACJI
            // ==========================================

            // PRIORYTET 1: LUFA (najbardziej specyficzne)
            // Musi być PRZED wieżyczką, bo lufa może mieć "Turret" w nazwie!
            if (name.find("Barrel") != std::string::npos ||
                name.find("Gun") != std::string::npos ||
                name.find("Cannon") != std::string::npos ||
                name.find("barrel") != std::string::npos) {

                objectShader->setMat4("model", tankBarrelNode->globalTransform);
            }
                // PRIORYTET 2: WIEŻYCZKA
            else if (name.find("Turret") != std::string::npos ||
                     name.find("turret") != std::string::npos ||
                     name.find("Tower") != std::string::npos) {

                objectShader->setMat4("model", tankTurretNode->globalTransform);
            }
                // PRIORYTET 3: KORPUS (domyślnie wszystko inne)
            else {
                objectShader->setMat4("model", tankBaseNode->globalTransform);
            }

            tankModel->meshes[i].Draw(*objectShader);
        }

        // WYŁĄCZ ANIMACJĘ po narysowaniu czołgu
        objectShader->setBool("isTrack", false);
    }

    // ==============================================
    // === RYSOWANIE PODŁOGI ===
    // ==============================================
    objectShader->setBool("isInstanced", false); // Podłoga nie jest instancjonowana

    glBindVertexArray(floorVAO);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, diffuseMapFloor);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, specularMapFloor);

    // Bierzemy macierz z grafu sceny (podłoga jest dzieckiem Root)
    objectShader->setMat4("model", floorNode->globalTransform);
    glDrawArrays(GL_TRIANGLES, 0, 6);

    // ==============================================
    // === RYSOWANIE DOMKÓW (Instancjonowanie) ===
    // ==============================================
    objectShader->setBool("isInstanced", true); // WŁĄCZAMY tryb instancji w shaderze

    // A) ŚCIANY DOMKÓW (Kostki)
    glBindVertexArray(wallsVAO);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, diffuseMapWalls);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, specularMapWalls);

    // Rysujemy 40000 domków jednym wywołaniem (korzystając z bufora instanceVBO)
    glDrawArraysInstanced(GL_TRIANGLES, 0, 36, amountOfHouses);

    // B) DACHY DOMKÓW (Piramidy)
    glBindVertexArray(roofVAO);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, diffuseMapRoof);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, specularMapRoof);

    // Rysujemy 40000 dachów jednym wywołaniem
    glDrawArraysInstanced(GL_TRIANGLES, 0, 12, amountOfHouses);

    // ==============================================
    // === WIZUALIZACJA ŚWIATEŁ (Kostki) ===
    // ==============================================
    lightSourceShader->use();
    lightSourceShader->setMat4("projection", projection);
    lightSourceShader->setMat4("view", view);

    glBindVertexArray(lightSourceVAO);
    glm::vec3 offColor = glm::vec3(0.2f, 0.2f, 0.2f); // Szary kolor jak wyłączone

    // 1. SŁOŃCE
    lightSourceShader->setMat4("model", sunNode->globalTransform);
    lightSourceShader->setVec3("lightColor", dirLightOn ? dirLightColor : offColor);
    glDrawArrays(GL_TRIANGLES, 0, 36);

    // 2. KULKA
    lightSourceShader->setMat4("model", pointLightNode->globalTransform);
    lightSourceShader->setVec3("lightColor", pointLightOn ? pointLightColor : offColor);
    glDrawArrays(GL_TRIANGLES, 0, 36);

    // 3. REFLEKTORY
    for (int i = 0; i < 2; i++) {
        lightSourceShader->setMat4("model", spotLightNodes[i]->globalTransform);
        lightSourceShader->setVec3("lightColor", spotLights[i].isOn ? spotLights[i].color : offColor);
        glDrawArrays(GL_TRIANGLES, 0, 36);
    }

    //skyBox
    // draw skybox as last
    glDepthFunc(
            GL_LEQUAL);  // change depth function so depth test passes when values are equal to depth buffer's content
    skyBoxShader->use();
    view = glm::mat4(glm::mat3(camera.GetViewMatrix())); // remove translation from the view matrix
    skyBoxShader->setMat4("view", view);
    skyBoxShader->setMat4("projection", projection);
    // skybox cube
    glBindVertexArray(skyboxVAO);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_CUBE_MAP, cubemapTexture);
    glDrawArrays(GL_TRIANGLES, 0, 36);
    glBindVertexArray(0);
    glDepthFunc(GL_LESS); // set depth function back to default





}


//===================my additional functions===================
// Standardowe ładowanie tekstur przez STB_IMAGE
unsigned int loadTexture(char const *path) {
    unsigned int textureID;
    glGenTextures(1, &textureID);

    int width, height, nrComponents;
    unsigned char *data = stbi_load(path, &width, &height, &nrComponents, 0);
    if (data) {
        GLenum format;
        if (nrComponents == 1) format = GL_RED;
        else if (nrComponents == 3) format = GL_RGB;
        else if (nrComponents == 4) format = GL_RGBA;

        glBindTexture(GL_TEXTURE_2D, textureID);
        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        stbi_image_free(data);
    } else {
        std::cout << "Texture failed to load at path: " << path << std::endl;
        stbi_image_free(data);
    }

    return textureID;
}

void calculateDeltaTime() {
    GLfloat currentFrame = glfwGetTime();
    deltaTime = currentFrame - lastFrame;
    lastFrame = currentFrame;
}

// loads a cubemap texture from 6 individual texture faces
// order:
// +X (right)
// -X (left)
// +Y (top)
// -Y (bottom)
// +Z (front)
// -Z (back)
// -------------------------------------------------------
unsigned int loadCubemap(std::vector<std::string> faces) {
    unsigned int textureID;
    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_CUBE_MAP, textureID);

    int width, height, nrChannels;
    for (unsigned int i = 0; i < faces.size(); i++) {
        unsigned char *data = stbi_load(faces[i].c_str(), &width, &height, &nrChannels, 0);
        if (data) {
            glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE,
                         data);
            stbi_image_free(data);
        } else {
            std::cout << "Cubemap texture failed to load at path: " << faces[i] << std::endl;
            stbi_image_free(data);
        }
    }
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);

    return textureID;
}

void buildTank() {
    // 1. KORPUS (Rodzic całego czołgu)
    tankBaseNode = new SceneNode("Tank_Base");
    tankBaseNode->Position = glm::vec3(0.0f, 0.5f, 0.0f); // Startowa pozycja czołgu
    tankBaseNode->Scale = glm::vec3(2.5f, 1.0f, 4.0f);    // Spłaszczony prostopadłościan
    root->addChild(tankBaseNode); // Podpinamy czołg do świata

    // 2. WIEŻYCZKA (Dziecko korpusu)
    tankTurretNode = new SceneNode("Tank_Turret");
    tankTurretNode->Position = glm::vec3(0.0f, 0.5f, 0.0f); // Położona na górze korpusu (względem rodzica!)
    tankTurretNode->Scale = glm::vec3(0.6f, 0.6f, 0.6f);    // Mniejsza od korpusu (skala jest mnożona przez rodzica!)
    // UWAGA: Skala w SceneNode dziedziczy. Jeśli Korpus ma skalę 4.0 w osi Z,
    // to dziecko ze skalą 1.0 też będzie rozciągnięte.
    // Żeby wieżyczka była "kształtna", trzeba skorygować skalę odwrotnie do rodzica
    // LUB (łatwiej) zbudować hierarchię tak, by geometria była dzieckiem węzła transformacji.
    // Ale w tej prostej wersji po prostu dobierzemy liczby "na oko".

    // Resetujemy skalę dziedziczoną (hack dla prostoty, żeby wieża nie była płaska jak korpus)
    // W idealnym grafie sceny geometria jest oddzielona od węzłów logicznych, ale tu robimy szybko.
    // Ustawmy pozycję wyżej.
    tankBaseNode->addChild(tankTurretNode);

    // 3. LUFA (Dziecko wieżyczki)
    tankBarrelNode = new SceneNode("Tank_Barrel");
    tankBarrelNode->Position = glm::vec3(0.0f, 0.0f, 0.5f); // Z przodu wieżyczki
    tankBarrelNode->Scale = glm::vec3(0.2f, 0.2f, 2.0f);    // Długa i cienka
    tankTurretNode->addChild(tankBarrelNode);

    // 4. KOŁA (Dzieci korpusu) - zrobimy 6 kół (po 3 na stronę)
    for (int i = 0; i < 6; i++) {
        SceneNode *wheel = new SceneNode("Wheel_" + std::to_string(i));
        float zPos = -0.3f + (i % 3) * 0.3f; // Rozstawienie wzdłuż
        float xPos = (i < 3) ? 0.55f : -0.55f; // Prawa lub lewa strona

        wheel->Position = glm::vec3(xPos, -0.2f, zPos);
        wheel->Scale = glm::vec3(0.2f, 0.4f, 0.2f);
        tankBaseNode->addChild(wheel);
        tankWheels.push_back(wheel);
    }

    // Aktualizujemy transformacje lokalne
    tankBaseNode->updateLocalTransform();
    tankTurretNode->updateLocalTransform();
    tankBarrelNode->updateLocalTransform();
    for (auto w: tankWheels) w->updateLocalTransform();
}


bool buildTankFromModel() {
    std::string rootPath = PROJECT_SOURCE_DIR;
    std::string TankModelPath = rootPath + "/res/models/tank/IS.obj";

    try {
        tankModel = new Model(TankModelPath.c_str());
        spdlog::info("Załadowano model czołgu z: {}", TankModelPath);
        tankModel->PrintMeshNames();
    } catch (const std::exception &e) {
        spdlog::error("Nie udało się załadować modelu czołgu: {}", e.what());
        return false;
    }

    return true;
}

void buildTankv2() {
    // 1. KORPUS (Rodzic całego czołgu)
    tankBaseNode = new SceneNode("Tank_Base");
    tankBaseNode->Position = glm::vec3(0.0f, -1.0f, 0.0f); // Podnieś wyżej żeby był widoczny
    tankBaseNode->Scale = glm::vec3(1.0f); // Jednostkowa skala dla modelu
    root->addChild(tankBaseNode);

    // 2. WIEŻYCZKA (Dziecko korpusu)
    tankTurretNode = new SceneNode("Tank_Turret");
    tankTurretNode->Position = glm::vec3(0.0f, 0.0f, 0.0f);
    tankTurretNode->Scale = glm::vec3(1.0f);
    tankBaseNode->addChild(tankTurretNode);

    // 3. LUFA (Dziecko wieżyczki)
    tankBarrelNode = new SceneNode("Tank_Barrel");
    tankBarrelNode->Position = glm::vec3(0.0f, 0.0f, 0.0f);
    tankBarrelNode->Scale = glm::vec3(1.0f);
    tankTurretNode->addChild(tankBarrelNode);

    // Aktualizuj transformacje
    tankBaseNode->updateLocalTransform();
    tankTurretNode->updateLocalTransform();
    tankBarrelNode->updateLocalTransform();

    spdlog::info("Zbudowano graf sceny czołgu");
}


//===================inti functions===================

bool init() {
    srand(time(nullptr)); // Ziarno losowości dla obrotów domków
    // ==============================================
    // === INICJALIZACJA GLFW I OKNA ===
    // ==============================================
    glfwSetErrorCallback(glfw_error_callback);
    if (!glfwInit()) {
        spdlog::error("Failed to initalize GLFW!");
        return false;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, GL_VERSION_MAJOR);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, GL_VERSION_MINOR);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);

    window = glfwCreateWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "OpenGL Project", NULL, NULL);
    if (window == NULL) {
        spdlog::error("Failed to create GLFW Window!");
        return false;
    }

    glfwMakeContextCurrent(window);
    glfwSwapInterval(1); // VSync (limit klatek do odświeżania monitora)

    if (!gladLoadGLLoader((GLADloadproc) glfwGetProcAddress)) {
        spdlog::error("Failed to initialize OpenGL loader!");
        return false;
    }

    glEnable(GL_DEPTH_TEST);

    camera.MovementSpeed = 20.0f; // Szybsza kamera dla dużej mapy

    // ==============================================
    // === KOMPILACJA SHADERÓW ===
    // ==============================================
    std::string rootPath = PROJECT_SOURCE_DIR;
    for (auto &c: rootPath) { if (c == '\\') c = '/'; }

    std::string lightVertPath = rootPath + "/res/shaders/lightSourceShader.vert";
    std::string lightFragPath = rootPath + "/res/shaders/lightSourceShader.frag";
    std::string objVertPath = rootPath + "/res/shaders/objectShader.vert";
    std::string objFragPath = rootPath + "/res/shaders/objectShader.frag";
    std::string skyVertPath = rootPath + "/res/shaders/skyBoxShader.vert";
    std::string skyFragPath = rootPath + "/res/shaders/skyBoxShader.frag";

    objectShader = new Shader(objVertPath.c_str(), objFragPath.c_str());
    lightSourceShader = new Shader(lightVertPath.c_str(), lightFragPath.c_str());
    skyBoxShader = new Shader(skyVertPath.c_str(), skyFragPath.c_str());

    // ==============================================
    // === DANE WIERZCHOŁKÓW ===
    // ==============================================

    // Kostka (Ściany)
    float vertices[] = {
            // Pozycje            // Normalne         // UV

            // TYŁ (Back face)
            -0.5f, -0.5f, -0.5f, 0.0f, 0.0f, -1.0f, 0.0f, 0.0f,
            0.5f, 0.5f, -0.5f, 0.0f, 0.0f, -1.0f, 1.0f, 1.0f,
            0.5f, -0.5f, -0.5f, 0.0f, 0.0f, -1.0f, 0.0f, 1.0f,
            0.5f, 0.5f, -0.5f, 0.0f, 0.0f, -1.0f, 1.0f, 1.0f,
            -0.5f, -0.5f, -0.5f, 0.0f, 0.0f, -1.0f, 0.0f, 0.0f,
            -0.5f, 0.5f, -0.5f, 0.0f, 0.0f, -1.0f, 1.0f, 0.0f,

            // PRZÓD (Front face)
            -0.5f, -0.5f, 0.5f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f,
            0.5f, -0.5f, 0.5f, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f,
            0.5f, 0.5f, 0.5f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f,
            0.5f, 0.5f, 0.5f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f,
            -0.5f, 0.5f, 0.5f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f,
            -0.5f, -0.5f, 0.5f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f,

            // LEWA (Left face)
            -0.5f, 0.5f, 0.5f, -1.0f, 0.0f, 0.0f, 1.0f, 1.0f,
            -0.5f, 0.5f, -0.5f, -1.0f, 0.0f, 0.0f, 1.0f, 0.0f,
            -0.5f, -0.5f, -0.5f, -1.0f, 0.0f, 0.0f, 0.0f, 0.0f,
            -0.5f, -0.5f, -0.5f, -1.0f, 0.0f, 0.0f, 0.0f, 0.0f,
            -0.5f, -0.5f, 0.5f, -1.0f, 0.0f, 0.0f, 0.0f, 1.0f,
            -0.5f, 0.5f, 0.5f, -1.0f, 0.0f, 0.0f, 1.0f, 1.0f,

            // PRAWA (Right face)
            0.5f, 0.5f, 0.5f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f,
            0.5f, -0.5f, -0.5f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f,
            0.5f, 0.5f, -0.5f, 1.0f, 0.0f, 0.0f, 1.0f, 1.0f,
            0.5f, -0.5f, -0.5f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f,
            0.5f, 0.5f, 0.5f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f,
            0.5f, -0.5f, 0.5f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f,

            // DÓŁ (Bottom face)
            -0.5f, -0.5f, -0.5f, 0.0f, -1.0f, 0.0f, 1.0f, 0.0f,
            0.5f, -0.5f, -0.5f, 0.0f, -1.0f, 0.0f, 1.0f, 1.0f,
            0.5f, -0.5f, 0.5f, 0.0f, -1.0f, 0.0f, 0.0f, 1.0f,
            0.5f, -0.5f, 0.5f, 0.0f, -1.0f, 0.0f, 0.0f, 1.0f,
            -0.5f, -0.5f, 0.5f, 0.0f, -1.0f, 0.0f, 0.0f, 0.0f,
            -0.5f, -0.5f, -0.5f, 0.0f, -1.0f, 0.0f, 1.0f, 0.0f,

            // GÓRA (Top face)
            -0.5f, 0.5f, -0.5f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f,
            0.5f, 0.5f, 0.5f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f,
            0.5f, 0.5f, -0.5f, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f,
            0.5f, 0.5f, 0.5f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f,
            -0.5f, 0.5f, -0.5f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f,
            -0.5f, 0.5f, 0.5f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f
    };

    // Piramida (Dach)
    float roofVertices[] = {
            // Przód
            // X, Y, Z   // Normalne       // UV
            -0.5f, 0.0f, 0.5f, 0.0f, 0.5f, 1.0f, 0.0f, 1.0f,
            0.5f, 0.0f, 0.5f, 0.0f, 0.5f, 1.0f, 1.0f, 1.0f,
            0.0f, 0.5f, 0.0f, 0.0f, 0.5f, 1.0f, 0.5f, 0.0f,

            // Prawa
            0.5f, 0.0f, 0.5f, 1.0f, 0.5f, 0.0f, 0.0f, 1.0f,
            0.5f, 0.0f, -0.5f, 1.0f, 0.5f, 0.0f, 1.0f, 1.0f,
            0.0f, 0.5f, 0.0f, 1.0f, 0.5f, 0.0f, 0.5f, 0.0f,

            // Tył
            0.5f, 0.0f, -0.5f, 0.0f, 0.5f, -1.0f, 0.0f, 1.0f,
            -0.5f, 0.0f, -0.5f, 0.0f, 0.5f, -1.0f, 1.0f, 1.0f,
            0.0f, 0.5f, 0.0f, 0.0f, 0.5f, -1.0f, 0.5f, 0.0f,

            // Lewa
            -0.5f, 0.0f, -0.5f, -1.0f, 0.5f, 0.0f, 0.0f, 1.0f,
            -0.5f, 0.0f, 0.5f, -1.0f, 0.5f, 0.0f, 1.0f, 1.0f,
            0.0f, 0.5f, 0.0f, -1.0f, 0.5f, 0.0f, 0.5f, 0.0f
    };

    // ==============================================
    // === ŁADOWANIE TEKSTUR ===
    // ==============================================
    diffuseMapWalls = loadTexture((rootPath + "/res/textures/container2.png").c_str());
    diffuseMapRoof = loadTexture((rootPath + "/res/textures/blue_wooden_roof.jpg").c_str());
    diffuseMapFloor = loadTexture((rootPath + "/res/textures/Poliigon_GrassPatchyGround.jpg").c_str());
    specularMapWalls = loadTexture((rootPath + "/res/textures/container2_specular.png").c_str());
    specularMapRoof = loadTexture((rootPath + "/res/textures/blue_wooden_roof_specular.png").c_str());
    specularMapFloor = loadTexture((rootPath + "/res/textures/Poliigon_GrassPatchyGround_specular.jpg").c_str());

    //czołg
    diffuseMapTank = loadTexture((rootPath + "/res/textures/tankTexture.jpg").c_str());

    // ==============================================
    // === GENEROWANIE GRAFU SCENY I POZYCJI ===
    // ==============================================
    // Obliczamy offset, żeby siatka domków była wycentrowana w (0,0,0)
    float startOffsetX = ((gridSizeX - 1) * spacing) / 2.0f;
    float startOffsetZ = ((gridSizeZ - 1) * spacing) / 2.0f;

    modelMatrices.clear();
    roofMatrices.clear();

    amountOfHouses = gridSizeX * gridSizeZ; // Ilość instancji

    modelMatrices.resize(amountOfHouses);
    roofMatrices.resize(amountOfHouses);

    // Budowa korzenia Grafu Sceny
    root = new SceneNode("Root");
    domkiNode = new SceneNode("Domki");
    root->addChild(domkiNode); // Podpinamy grupę domków pod korzeń

    // Węzeł podłogi
    floorNode = new SceneNode("Podloga");
    floorNode->Position = glm::vec3(0.0f);
    floorNode->Scale = glm::vec3(1.0f);
    floorNode->updateLocalTransform();
    root->addChild(floorNode); // Podłoga też jest dzieckiem korzenia

    int index = 0;
    // Pętla generująca domki na siatce X * Z
    for (int z = 0; z < gridSizeZ; z++) {
        for (int x = 0; x < gridSizeX; x++) {

            float xPos = (x * spacing) - startOffsetX;
            float zPos = (z * spacing) - startOffsetZ;

            // Tworzymy węzły dla pojedynczego domku
            auto *domek = new SceneNode("Domek_" + std::to_string(index));
            auto *dach = new SceneNode("Dach_" + std::to_string(index));

            // Losowy obrót, żeby osiedle wyglądało naturalniej
            float randomRotY = (float) (rand() % 31) - 15.0f;

            // Konfiguracja Domku (Rodzic)
            domek->Position = glm::vec3(xPos, 0.0f, zPos);
            domek->Scale = glm::vec3(2.0f); // Skala 2.0
            domek->Rotation = glm::vec3(0.0f, randomRotY, 0.0f);
            domek->updateLocalTransform();

            // Konfiguracja Dachu (Dziecko)
            // Dach podnosimy o 0.5 (na szczyt kostki), bo jego geometria zaczyna się od 0
            dach->Position = glm::vec3(0.0f, 0.5f, 0.0f);
            dach->Scale = glm::vec3(1.0f);
            dach->updateLocalTransform();

            // Budowa hierarchii: Domek -> Dach
            domek->addChild(dach);
            domkiNode->addChild(domek);

            // Zapisujemy wskaźniki, żeby mieć do nich dostęp w GUI
            domkiNodes.push_back(domek);
            dachNodes.push_back(dach);

            index++;
        }
    }

    // Dodajemy światła do Grafu Sceny (żeby ruszały się razem z całą sceną)

    // 1. SŁOŃCE
    sunNode = new SceneNode("Slonce_Wizualizacja");
    sunNode->Position = -glm::normalize(dirLightDirection) * 20.0f;
    sunNode->Scale = glm::vec3(1.5f);
    sunNode->updateLocalTransform();
    root->addChild(sunNode);

    // 2. KULKA LATAJĄCA
    pointLightNode = new SceneNode("Latajaca_Kulka");
    pointLightNode->Position = pointLightPos;
    pointLightNode->Scale = glm::vec3(0.5f);
    pointLightNode->updateLocalTransform();
    root->addChild(pointLightNode);

    // 3. REFLEKTORY
    spotLightNodes.clear();
    for (int i = 0; i < 2; i++) {
        std::string name = "Reflektor_" + std::to_string(i);
        SceneNode *spotNode = new SceneNode(name);

        spotNode->Position = spotLights[i].position;
        spotNode->Scale = glm::vec3(0.3f);
        spotNode->updateLocalTransform();

        root->addChild(spotNode);
        spotLightNodes.push_back(spotNode);
    }

    // Obliczanie rozmiaru podłogi (żeby pasowała idealnie do siatki domków)
    float mapSizeX = gridSizeX * spacing;
    float mapSizeZ = gridSizeZ * spacing;

    float halfSizeX = mapSizeX / 2.0f;
    float halfSizeZ = mapSizeZ / 2.0f;

    float uvTilingX = (float) gridSizeX;
    float uvTilingZ = (float) gridSizeZ;

    float floorY = -1.01f;

    float floorVertices[] = {
            // Pozycje (X, Y, Z)          // Normalne       // UV
            halfSizeX, floorY, halfSizeZ, 0.0f, 1.0f, 0.0f, uvTilingX, 0.0f,
            -halfSizeX, floorY, halfSizeZ, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f,
            -halfSizeX, floorY, -halfSizeZ, 0.0f, 1.0f, 0.0f, 0.0f, uvTilingZ,

            halfSizeX, floorY, halfSizeZ, 0.0f, 1.0f, 0.0f, uvTilingX, 0.0f,
            -halfSizeX, floorY, -halfSizeZ, 0.0f, 1.0f, 0.0f, 0.0f, uvTilingZ,
            halfSizeX, floorY, -halfSizeZ, 0.0f, 1.0f, 0.0f, uvTilingX, uvTilingZ
    };


    // --- BUFORY DLA INSTANCJI ---
    // Tworzymy VBO, które będą trzymać macierze dla każdego z 40000 domków

    // 1. VBO dla Ścian
    glGenBuffers(1, &instanceVBO);
    glBindBuffer(GL_ARRAY_BUFFER, instanceVBO);
    glBufferData(GL_ARRAY_BUFFER, amountOfHouses * sizeof(glm::mat4), nullptr, GL_DYNAMIC_DRAW);

    // 2. VBO dla Dachów
    glGenBuffers(1, &roofInstanceVBO);
    glBindBuffer(GL_ARRAY_BUFFER, roofInstanceVBO);
    glBufferData(GL_ARRAY_BUFFER, amountOfHouses * sizeof(glm::mat4), nullptr, GL_DYNAMIC_DRAW);

    // ==========================================================
    // === KONFIGURACJA VAO (Vertex Array Objects) ===
    // ==============================================

    // --- VAO ŚCIAN ---
    glGenVertexArrays(1, &wallsVAO);
    glGenBuffers(1, &wallsVBO);

    glBindVertexArray(wallsVAO);

    // Wgrywamy geometrię kostki
    glBindBuffer(GL_ARRAY_BUFFER, wallsVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    // Atrybuty wierzchołka (Pozycja, Normalna, UV)
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void *) 0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void *) (3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void *) (6 * sizeof(float)));
    glEnableVertexAttribArray(2);

    // Atrybuty instancji (Macierz Modelu 4x4)
    // Macierz zajmuje 4 sloty atrybutów (loc 3, 4, 5, 6)
    glBindBuffer(GL_ARRAY_BUFFER, instanceVBO);
    std::size_t vec4Size = sizeof(glm::vec4);

    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 4, GL_FLOAT, GL_FALSE, 4 * vec4Size, (void *) 0);
    glVertexAttribDivisor(3, 1);

    glEnableVertexAttribArray(4);
    glVertexAttribPointer(4, 4, GL_FLOAT, GL_FALSE, 4 * vec4Size, (void *) (vec4Size));
    glVertexAttribDivisor(4, 1);

    glEnableVertexAttribArray(5);
    glVertexAttribPointer(5, 4, GL_FLOAT, GL_FALSE, 4 * vec4Size, (void *) (2 * vec4Size));
    glVertexAttribDivisor(5, 1);

    glEnableVertexAttribArray(6);
    glVertexAttribPointer(6, 4, GL_FLOAT, GL_FALSE, 4 * vec4Size, (void *) (3 * vec4Size));
    glVertexAttribDivisor(6, 1);

    // --- VAO DACHU ---
    glGenVertexArrays(1, &roofVAO);
    glGenBuffers(1, &roofVBO);

    glBindVertexArray(roofVAO);

    // Geometria dachu (piramida)
    glBindBuffer(GL_ARRAY_BUFFER, roofVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(roofVertices), roofVertices, GL_STATIC_DRAW);

    // Atrybuty geometrii (takie same jak wyżej)
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void *) 0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void *) (3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void *) (6 * sizeof(float)));
    glEnableVertexAttribArray(2);

    // Atrybuty instancji (takie same jak dla ścian)
    glBindBuffer(GL_ARRAY_BUFFER, roofInstanceVBO);

    vec4Size = sizeof(glm::vec4);
    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 4, GL_FLOAT, GL_FALSE, 4 * vec4Size, (void *) 0);
    glVertexAttribDivisor(3, 1);

    glEnableVertexAttribArray(4);
    glVertexAttribPointer(4, 4, GL_FLOAT, GL_FALSE, 4 * vec4Size, (void *) (vec4Size));
    glVertexAttribDivisor(4, 1);

    glEnableVertexAttribArray(5);
    glVertexAttribPointer(5, 4, GL_FLOAT, GL_FALSE, 4 * vec4Size, (void *) (2 * vec4Size));
    glVertexAttribDivisor(5, 1);

    glEnableVertexAttribArray(6);
    glVertexAttribPointer(6, 4, GL_FLOAT, GL_FALSE, 4 * vec4Size, (void *) (3 * vec4Size));
    glVertexAttribDivisor(6, 1);

    // --- VAO ŚWIATŁA (Wizualizacja) ---
    glGenVertexArrays(1, &lightSourceVAO);
    glBindVertexArray(lightSourceVAO);

    glBindBuffer(GL_ARRAY_BUFFER, wallsVBO); // Używamy tej samej kostki co domki
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void *) 0);
    glEnableVertexAttribArray(0);

    glBindVertexArray(0);

    // --- VAO PODŁOGI ---
    glGenVertexArrays(1, &floorVAO);
    glGenBuffers(1, &floorVBO);

    glBindVertexArray(floorVAO);
    glBindBuffer(GL_ARRAY_BUFFER, floorVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(floorVertices), floorVertices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void *) 0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void *) (3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void *) (6 * sizeof(float)));
    glEnableVertexAttribArray(2);

    glBindVertexArray(0);

    // Konfiguracja jednostek tekstur w shaderze
    objectShader->use();
    objectShader->setInt("material.diffuse", 0);
    objectShader->setInt("material.specular", 1);

    // Callbacki
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);
    glfwSetKeyCallback(window, key_callback);

    spdlog::info("Utworzono {} domków (siatka {}x{})", amountOfHouses, gridSizeX, gridSizeZ);

    // --- INICJALNY UPDATE MACIERZY ---
    // Robimy to raz na starcie, żeby nie obciążać CPU w pętli renderowania
    root->updateGlobal();

    for (int i = 0; i < amountOfHouses; i++) {
        modelMatrices[i] = domkiNodes[i]->globalTransform;
        roofMatrices[i] = dachNodes[i]->globalTransform;
    }

    //SKYBOX
    float skyboxVertices[] = {
            // positions
            -1.0f, 1.0f, -1.0f,
            -1.0f, -1.0f, -1.0f,
            1.0f, -1.0f, -1.0f,
            1.0f, -1.0f, -1.0f,
            1.0f, 1.0f, -1.0f,
            -1.0f, 1.0f, -1.0f,

            -1.0f, -1.0f, 1.0f,
            -1.0f, -1.0f, -1.0f,
            -1.0f, 1.0f, -1.0f,
            -1.0f, 1.0f, -1.0f,
            -1.0f, 1.0f, 1.0f,
            -1.0f, -1.0f, 1.0f,

            1.0f, -1.0f, -1.0f,
            1.0f, -1.0f, 1.0f,
            1.0f, 1.0f, 1.0f,
            1.0f, 1.0f, 1.0f,
            1.0f, 1.0f, -1.0f,
            1.0f, -1.0f, -1.0f,

            -1.0f, -1.0f, 1.0f,
            -1.0f, 1.0f, 1.0f,
            1.0f, 1.0f, 1.0f,
            1.0f, 1.0f, 1.0f,
            1.0f, -1.0f, 1.0f,
            -1.0f, -1.0f, 1.0f,

            -1.0f, 1.0f, -1.0f,
            1.0f, 1.0f, -1.0f,
            1.0f, 1.0f, 1.0f,
            1.0f, 1.0f, 1.0f,
            -1.0f, 1.0f, 1.0f,
            -1.0f, 1.0f, -1.0f,

            -1.0f, -1.0f, -1.0f,
            -1.0f, -1.0f, 1.0f,
            1.0f, -1.0f, -1.0f,
            1.0f, -1.0f, -1.0f,
            -1.0f, -1.0f, 1.0f,
            1.0f, -1.0f, 1.0f
    };
    glGenVertexArrays(1, &skyboxVAO);
    glGenBuffers(1, &skyboxVBO);
    glBindVertexArray(skyboxVAO);
    glBindBuffer(GL_ARRAY_BUFFER, skyboxVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(skyboxVertices), &skyboxVertices, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void *) 0);

    std::vector<std::string> faces
            {
                    rootPath + "/res/textures/skybox/right.jpg",
                    rootPath + "/res/textures/skybox/left.jpg",
                    rootPath + "/res/textures/skybox/top.jpg",
                    rootPath + "/res/textures/skybox/bottom.jpg",
                    rootPath + "/res/textures/skybox/front.jpg",
                    rootPath + "/res/textures/skybox/back.jpg"
            };
    cubemapTexture = loadCubemap(faces);

    skyBoxShader->use();
    skyBoxShader->setInt("skybox", 0);


    glGenVertexArrays(1, &tankVAO);
    glBindVertexArray(tankVAO);

    glBindBuffer(GL_ARRAY_BUFFER, wallsVBO); // Używamy tej samej geometrii co domki!

    // Konfigurujemy TYLKO atrybuty wierzchołka (0, 1, 2), BEZ macierzy (3, 4, 5, 6)
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void *) 0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void *) (3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void *) (6 * sizeof(float)));
    glEnableVertexAttribArray(2);

    glBindVertexArray(0);

    //czołg
    buildTankv2();
    buildTankFromModel();


    // Wysyłamy dane do GPU
    glBindBuffer(GL_ARRAY_BUFFER, instanceVBO);
    glBufferSubData(GL_ARRAY_BUFFER, 0, amountOfHouses * sizeof(glm::mat4), modelMatrices.data());

    glBindBuffer(GL_ARRAY_BUFFER, roofInstanceVBO);
    glBufferSubData(GL_ARRAY_BUFFER, 0, amountOfHouses * sizeof(glm::mat4), roofMatrices.data());

    return true;
}


//===================gui functions===================
void init_imgui() {
    // Inicjalizacja ImGui
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO &io = ImGui::GetIO();
    (void) io;

    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init(glsl_version);

    ImGui::StyleColorsDark();
}

void imgui_begin() {
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
}

void imgui_render() {
    // Panel kontrolny aplikacji
    {
        static float f = 0.0f;
        static int counter = 0;

        ImGui::Begin("Panel Kontrolny", nullptr, ImGuiWindowFlags_AlwaysAutoResize);
        ImGui::ColorEdit3("Kolor tła", (float *) &clear_color);
        ImGui::Separator();

        // Info o trybie sterowania
        if (currentMode == GUI) {
            ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f), "TRYB 1: GUI (Myszka odblokowana)");
            ImGui::Text("Wcisnij 'Q' aby wrocic do kamery");
        } else if (currentMode == FREE_CAMERA) {
            ImGui::TextColored(ImVec4(0.0f, 0.0f, 1.0f, 1.0f), "TRYB 2: KAMERA (Sterowanie WSAD)");
            ImGui::Text("Wcisnij 'Q' aby zmienic ustawienia");
        } else if (currentMode == TANK_CONTROL) {
            ImGui::TextColored(ImVec4(0.0f, 1.0f, 0.0f, 1.0f), "TRYB 3: CZOLG (Sterowanie WSAD)");
        }
        ImGui::Text("1: Gui");
        ImGui::Text("2: Kamera");
        ImGui::Text("3: Czolg");

        ImGui::Separator();
        ImGui::Text("Oswietlenie:");

        // Sterowanie Słońcem
        if (ImGui::CollapsingHeader("Swiatlo Kierunkowe")) {
            ImGui::Checkbox("Wlacz##Dir", &dirLightOn);
            ImGui::ColorEdit3("Kolor##Dir", (float *) &dirLightColor);
            ImGui::SliderFloat3("Kierunek##Dir", (float *) &dirLightDirection, -1.0f, 1.0f);
        }

        // Sterowanie Latającą Kulką
        if (ImGui::CollapsingHeader("Swiatlo Punktowe (Latajace)")) {
            ImGui::Checkbox("Wlacz swiatlo", &pointLightOn);
            ImGui::Checkbox("Animuj ruch", &pointLightAnimate);
            ImGui::ColorEdit3("Kolor##Point", (float *) &pointLightColor);

            // Jeśli animacja wyłączona, pozwalamy na ręczne przesuwanie
            if (!pointLightAnimate) {
                if (ImGui::SliderFloat3("Pozycja", (float *) &pointLightNode->Position.x, -20.0f, 20.0f)) {
                    pointLightNode->updateLocalTransform();
                }
            }
        }

        // Sterowanie Reflektorami
        if (ImGui::CollapsingHeader("Reflektory")) {
            for (int i = 0; i < 2; i++) {
                ImGui::PushID(i);
                ImGui::Text("Reflektor %d", i + 1);
                ImGui::Checkbox("Wlacz", &spotLights[i].isOn);
                ImGui::ColorEdit3("Kolor", (float *) &spotLights[i].color);

                // Ważne: Aktualizacja pozycji w grafie sceny przy zmianie suwaka
                if (ImGui::SliderFloat3("Pozycja", (float *) &spotLights[i].position, -20.0f, 20.0f)) {
                    spotLightNodes[i]->Position = spotLights[i].position;
                    spotLightNodes[i]->updateLocalTransform();
                }

                ImGui::SliderFloat3("Kierunek", (float *) &spotLights[i].direction, -1.0f, 1.0f);
                ImGui::Separator();
                ImGui::PopID();
            }
        }

        ImGui::Separator();
        ImGui::Text("Edycja Grafu Sceny");

        // Obliczamy indeks domku na środku mapy
        static int selectedIndex = (gridSizeZ / 2) * gridSizeX + (gridSizeX / 2);

        if (ImGui::Button("<")) selectedIndex--;
        ImGui::SameLine();
        if (ImGui::Button(">")) selectedIndex++;
        ImGui::SameLine();
        ImGui::InputInt("Indeks Domku", &selectedIndex);

        if (selectedIndex < 0) selectedIndex = 0;
        if (selectedIndex >= amountOfHouses) selectedIndex = amountOfHouses - 1;

        if (amountOfHouses > 0) {
            SceneNode *selectedDomek = domkiNodes[selectedIndex];
            SceneNode *selectedDach = dachNodes[selectedIndex];

            ImGui::Text("Edycja Domku nr: %d", selectedIndex);

            // --- 1. EDYCJA DOMKU (RODZIC) ---
            ImGui::PushID("DomekGUI");
            ImGui::TextColored(ImVec4(1, 1, 0, 1), "DOMEK (Sciany + Dach)");

            bool updateDomek = false;
            // Edytujemy pozycję/rotację/skalę wybranego węzła
            if (ImGui::DragFloat3("Pozycja", &selectedDomek->Position.x, 0.1f)) updateDomek = true;
            if (ImGui::DragFloat3("Rotacja", &selectedDomek->Rotation.x, 1.0f)) updateDomek = true;
            if (ImGui::DragFloat3("Skala", &selectedDomek->Scale.x, 0.05f)) updateDomek = true;

            if (updateDomek) {
                // A. Przeliczamy hierarchię w grafie
                selectedDomek->updateLocalTransform();
                selectedDomek->updateGlobal();
                selectedDach->updateGlobal(); // Dach też się zmienił, bo jest dzieckiem

                // B. Wysyłamy do GPU tylko ten jeden zmieniony domek (Optymalizacja)
                GLintptr offset = selectedIndex * sizeof(glm::mat4);
                GLsizeiptr size = sizeof(glm::mat4);

                glBindBuffer(GL_ARRAY_BUFFER, instanceVBO);
                glBufferSubData(GL_ARRAY_BUFFER, offset, size, glm::value_ptr(selectedDomek->globalTransform));

                glBindBuffer(GL_ARRAY_BUFFER, roofInstanceVBO);
                glBufferSubData(GL_ARRAY_BUFFER, offset, size, glm::value_ptr(selectedDach->globalTransform));
            }
            ImGui::PopID();

            ImGui::Separator();

            // --- 2. EDYCJA DACHU (DZIECKO) ---
            ImGui::PushID("DachGUI");
            ImGui::TextColored(ImVec4(0, 1, 1, 1), "DACH (Tylko dach)");

            bool updateDach = false;
            if (ImGui::DragFloat3("Pozycja", &selectedDach->Position.x, 0.05f)) updateDach = true;
            if (ImGui::DragFloat3("Rotacja", &selectedDach->Rotation.x, 1.0f)) updateDach = true;
            if (ImGui::DragFloat3("Skala", &selectedDach->Scale.x, 0.05f)) updateDach = true;

            if (updateDach) {
                selectedDach->updateLocalTransform();
                selectedDach->updateGlobal();

                GLintptr offset = selectedIndex * sizeof(glm::mat4);
                GLsizeiptr size = sizeof(glm::mat4);

                glBindBuffer(GL_ARRAY_BUFFER, roofInstanceVBO);
                glBufferSubData(GL_ARRAY_BUFFER, offset, size, glm::value_ptr(selectedDach->globalTransform));
            }
            ImGui::PopID();
        }


        ImGui::Separator();
        if (ImGui::CollapsingHeader("STEROWANIE CZOŁGIEM")) {
            if (tankBaseNode) {
                // Jazda czołgiem (całość)
                if (ImGui::SliderFloat3("Pozycja Czołgu", &tankBaseNode->Position.x, -50.0f, 50.0f)) {
                    tankBaseNode->updateLocalTransform();
                }
                if (ImGui::SliderFloat("Obrót Czołgu", &tankBaseNode->Rotation.y, 0.0f, 360.0f)) {
                    tankBaseNode->updateLocalTransform();
                }

                ImGui::Separator();

                // Obrót wieżyczki (Niezależny!)
                if (ImGui::SliderFloat("Obrót Wieży", &tankTurretNode->Rotation.y, -180.0f, 180.0f)) {
                    tankTurretNode->updateLocalTransform();
                }

                // Podnoszenie lufy
                if (ImGui::SliderFloat("Kąt Lufy", &tankBarrelNode->Rotation.x, -45.0f, 0.0f)) {
                    tankBarrelNode->updateLocalTransform();
                }
            }
        }

        ImGui::Separator();
        ImGui::Text("Application average %.3f ms/frame (%.1f FPS)", 1000.0f / ImGui::GetIO().Framerate,
                    ImGui::GetIO().Framerate);

        ImGui::End();
    }

}


void imgui_end() {
    ImGui::Render();
    int display_w, display_h;
    glfwMakeContextCurrent(window);
    glfwGetFramebufferSize(window, &display_w, &display_h);

    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}


//===================movement===================
void mouse_callback(GLFWwindow *window, double xpos, double ypos) {
    if (currentMode == GUI)
        return;

    if (firstMouse) {
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
    }

    float deltaX = xpos - lastX;
    float deltaY = lastY - ypos;

    lastX = xpos;
    lastY = ypos;

    if (currentMode == FREE_CAMERA) {
        camera.ProcessMouseMovement(deltaX, deltaY);
    }

    if (currentMode == TANK_CONTROL) {
        turretYaw += deltaX * mouseSensitivity;
        //barrelPitch -= deltaY * mouseSensitivity;

        //barrelPitch = glm::clamp(barrelPitch, minPitch, maxPitch);
    }
}


void scroll_callback(GLFWwindow *window, double xoffset, double yoffset) {
    ImGuiIO &io = ImGui::GetIO();
    if (currentMode == GUI || io.WantCaptureMouse) return;

    camera.ProcessMouseScroll(yoffset);
}

void key_callback(GLFWwindow *window, int key, int scancode, int action, int mods) {
    if (action != GLFW_PRESS) return;

    if (key == GLFW_KEY_1) {
        currentMode = GUI;
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
    } else if (key == GLFW_KEY_2) {
        currentMode = FREE_CAMERA;
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    } else if (key == GLFW_KEY_3) {
        currentMode = TANK_CONTROL;
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    }
}

void end_frame() {
    glfwPollEvents();
    glfwMakeContextCurrent(window);
    glfwSwapBuffers(window);
}