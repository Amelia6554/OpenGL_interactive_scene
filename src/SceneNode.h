//
// Created by Amelia on 08.12.2025.
//

#ifndef OPENGLGP_SCENENODE_H
#define OPENGLGP_SCENENODE_H

#endif //OPENGLGP_SCENENODE_H


#pragma once
#include <vector>
#include <string>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

struct SceneNode {
    std::string name;
    glm::mat4 localTransform = glm::mat4(1.0f);
    glm::mat4 globalTransform = glm::mat4(1.0f);
    std::vector<SceneNode*> children;
    SceneNode* parent = nullptr;

    SceneNode(const std::string& n) : name(n) {}

    void addChild(SceneNode* c) {
        c->parent = this;
        children.push_back(c);
    }

    void updateGlobal() {
        if (parent)
            globalTransform = parent->globalTransform * localTransform;
        else
            globalTransform = localTransform;

        for (auto* c : children)
            c->updateGlobal();
    }

    // === NOWE POLA TRANSFORMACJI ===
    glm::vec3 Position = glm::vec3(0.0f);
    glm::vec3 Rotation = glm::vec3(0.0f); // W stopniach (Euler angles)
    glm::vec3 Scale    = glm::vec3(1.0f);

    // Funkcja przeliczająca te 3 wektory na macierz
    void updateLocalTransform() {
        glm::mat4 mat = glm::mat4(1.0f);

        // 1. Przesunięcie
        mat = glm::translate(mat, Position);

        // 2. Rotacja (kolejność Y -> X -> Z lub inna, tu: XYZ)
        mat = glm::rotate(mat, glm::radians(Rotation.x), glm::vec3(1.0f, 0.0f, 0.0f));
        mat = glm::rotate(mat, glm::radians(Rotation.y), glm::vec3(0.0f, 1.0f, 0.0f));
        mat = glm::rotate(mat, glm::radians(Rotation.z), glm::vec3(0.0f, 0.0f, 1.0f));

        // 3. Skala
        mat = glm::scale(mat, Scale);

        localTransform = mat;
    }
};
