#include "raylib.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <algorithm>
#include <cstdlib> 

using namespace std;

// ------   COLOR PALETTE   ------   
const Color BG_COLOR = { 240, 242, 245, 255 };      // Soft Gray-Blue Background
const Color CARD_COLOR = { 255, 255, 255, 255 };    // Pure White Cards
const Color PRIMARY_COLOR = { 66, 133, 244, 255 };  // "Google Blue"
const Color HOVER_COLOR = { 85, 148, 247, 255 };    // Lighter Blue
const Color TEXT_DARK = { 50, 50, 50, 255 };        // Dark Gray (Softer than Black)
const Color TEXT_LIGHT = { 120, 120, 120, 255 };    // Light Gray for labels
const Color BORDER_COLOR = { 220, 220, 220, 255 };  // Subtle borders

const int SCREEN_WIDTH = 1000;
const int SCREEN_HEIGHT = 750;

// --- GLOBAL FONT ---
Font appFont; // We will try to load a smooth font

struct Classmate {
    string id;
    string name;
    string email;
    string availability;
    string preferences;
    string teamRole;
    string skillTag;
    string generalSkill;
};

enum AppState { MENU, VIEW_ALL, SEARCH, SIGNUP };

// --- HELPER FUNCTIONS ---
string toLower(string s) {
    transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return std::tolower(c); });
    return s;
}

// Wrapper to draw text using our custom font (or default if missing)
void DrawTextStyled(const char* text, float x, float y, float fontSize, Color color, bool isBold = false) {
    if (appFont.texture.id == 0) {
        // Fallback to default pixel font if custom load failed
        DrawText(text, (int)x, (int)y, (int)fontSize, color);
    }
    else {
        // Use high-quality smooth font
        // Note: Raylib fonts don't have "bold" built-in unless you load a bold TTF.
        // We simulate bold by drawing it twice with a 1px offset if needed, or just keep it clean.
        DrawTextEx(appFont, text, { x, y }, fontSize, 1.0f, color);
    }
}

vector<Classmate> loadData(const string& filePath) {
    ifstream check(filePath);
    if (!check.good()) {
        // Only curl if file is missing
        system("curl -L -o data.csv \"https://docs.google.com/spreadsheets/d/e/2PACX-1vQtKdhwyyi5xJ4-v7SZbYiNKYJ7-8I5PpDZ5vIDq8r0pWbk16NueU2mJB7ebNLYtNYe_bigTp2Uo9wJ/pub?output=csv\"");
    }
    check.close();

    vector<Classmate> cls;
    ifstream file(filePath);
    if (!file.is_open()) return cls;

    string line;
    getline(file, line); 

    while (getline(file, line)) {
        if (line.empty() || line == "\r") continue;
        stringstream ss(line);
        Classmate c;
        getline(ss, c.id, ',');
        getline(ss, c.name, ',');
        getline(ss, c.email, ',');
        getline(ss, c.availability, ',');
        getline(ss, c.preferences, ',');
        getline(ss, c.teamRole, ',');
        getline(ss, c.skillTag, ',');
        getline(ss, c.generalSkill, ',');
        cls.push_back(c);
    }
    file.close();
    return cls;
}

void appendUser(const string& filePath, const Classmate& c) {
    ofstream out(filePath, ios::app);
    if (out.is_open()) {
        out << '\n' << c.id << ',' << c.name << ',' << c.email << ','
            << c.availability << ',' << c.preferences << ',' << c.teamRole
            << ',' << c.skillTag << ',' << c.generalSkill;
        out.close();
    }
}

// --- GUI WIDGETS ---

bool GuiButton(Rectangle bounds, const char* text) {
    Vector2 mousePoint = GetMousePosition();
    bool isHover = CheckCollisionPointRec(mousePoint, bounds);
    bool clicked = false;

    // Shadow (Simulates depth)
    DrawRectangleRounded({ bounds.x + 2, bounds.y + 4, bounds.width, bounds.height }, 0.3f, 10, Fade(BLACK, 0.1f));

    if (isHover) {
        DrawRectangleRounded(bounds, 0.3f, 10, HOVER_COLOR);
        if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) clicked = true;
    }
    else {
        DrawRectangleRounded(bounds, 0.3f, 10, PRIMARY_COLOR);
    }

    // Measure text to center it perfectly
    Vector2 textSize = MeasureTextEx(appFont, text, 20, 1.0f);
    if (appFont.texture.id == 0) textSize = { (float)MeasureText(text, 20), 20 }; // Fallback measure

    DrawTextStyled(text, bounds.x + (bounds.width - textSize.x) / 2, bounds.y + (bounds.height - textSize.y) / 2, 20, WHITE);

    return clicked;
}

bool GuiTextBox(Rectangle bounds, string& buffer, bool isActive, const char* placeholder) {
    Vector2 mousePoint = GetMousePosition();

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        if (CheckCollisionPointRec(mousePoint, bounds)) isActive = true;
        else isActive = false;
    }

    // Background
    DrawRectangleRounded(bounds, 0.2f, 6, isActive ? WHITE : Fade(WHITE, 0.8f));

    // --- THE FIX IS HERE ---
    // We removed the '2' argument. The line will be 1px thick now, which works on all versions.
    DrawRectangleRoundedLines(bounds, 0.2f, 6, isActive ? PRIMARY_COLOR : BORDER_COLOR);

    float padding = 10;

    // Placeholder or Actual Text
    if (buffer.empty() && !isActive) {
        DrawTextStyled(placeholder, bounds.x + padding, bounds.y + 8, 20, Fade(TEXT_LIGHT, 0.6f));
    }
    else {
        DrawTextStyled(buffer.c_str(), bounds.x + padding, bounds.y + 8, 20, TEXT_DARK);
    }

    // Cursor
    if (isActive) {
        if ((int)(GetTime() * 2) % 2 == 0) {
            Vector2 textSize = MeasureTextEx(appFont, buffer.c_str(), 20, 1.0f);
            if (appFont.texture.id == 0) textSize.x = (float)MeasureText(buffer.c_str(), 20);

            DrawRectangle((int)(bounds.x + padding + textSize.x + 2), (int)(bounds.y + 10), 2, 20, PRIMARY_COLOR);
        }

        int key = GetCharPressed();
        while (key > 0) {
            if ((key >= 32) && (key <= 125)) {
                buffer += (char)key;
            }
            key = GetCharPressed();
        }
        if (IsKeyPressed(KEY_BACKSPACE) && !buffer.empty()) {
            buffer.pop_back();
        }
    }
    return isActive;
}

void DrawClassmateCard(Classmate c, float x, float y) {
    Rectangle cardRect = { x, y, 900, 130 };
    
    // Card Shadow
    DrawRectangleRounded({ x + 4, y + 4, 900, 130 }, 0.15f, 10, Fade(BLACK, 0.05f));
    // Card Body
    DrawRectangleRounded(cardRect, 0.15f, 10, CARD_COLOR);
    // Left Colored Accent
    DrawRectangleRounded({ x, y, 10, 130 }, 0.15f, 10, PRIMARY_COLOR);
    // Fix the left corner rounding artifact by drawing a square over the inner corner
    DrawRectangle((int)x + 5, (int)y, 5, 130, PRIMARY_COLOR);

    // Content
    DrawTextStyled(c.name.c_str(), x + 30, y + 15, 24, TEXT_DARK, true); // Name bigger
    
    DrawTextStyled("Role:", x + 30, y + 50, 18, TEXT_LIGHT);
    DrawTextStyled(c.teamRole.c_str(), x + 90, y + 50, 18, TEXT_DARK);

    DrawTextStyled("Skills:", x + 30, y + 80, 18, TEXT_LIGHT);
    DrawTextStyled(c.skillTag.c_str(), x + 90, y + 80, 18, PRIMARY_COLOR);

    // ID and Email on the right side
    float rightAlign = x + 600;
    DrawTextStyled(c.id.c_str(), rightAlign, y + 15, 18, Fade(TEXT_LIGHT, 0.5f));
    DrawTextStyled(c.email.c_str(), rightAlign, y + 50, 16, TEXT_LIGHT);
}

// --- MAIN ---

int main() {
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Team Finder - Educational Edition");
    SetTargetFPS(60);

    // *** FONT LOADING (The trick to making it look clean) ***
    // Raylib looks for this file in your project folder. 
    // If you have "arial.ttf" or "roboto.ttf", put it next to main.cpp and change the name below.
    // If it fails, it will just use the pixel font.
    // ... inside main() ...

    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Team Finder - Educational Edition");
    SetTargetFPS(60);

    // *** THE FIX IS HERE ***
    // We point directly to the Windows Fonts folder so you don't have to copy files.
    // This loads the smooth Arial font directly from your system.
    appFont = LoadFontEx("C:/Windows/Fonts/arial.ttf", 32, 0, 250);

    // If Arial doesn't exist (rare), try Segoe UI (the standard Windows 10/11 font)
    if (appFont.texture.id == 0) {
        appFont = LoadFontEx("C:/Windows/Fonts/segoeui.ttf", 32, 0, 250);
    }

    // This makes the font look smooth instead of pixelated
    SetTextureFilter(appFont.texture, TEXTURE_FILTER_BILINEAR);

    // ... rest of your code ...
    
    // Filter the texture to make text smooth even if scaled
    SetTextureFilter(appFont.texture, TEXTURE_FILTER_BILINEAR);

    string filePath = "data.csv";
    vector<Classmate> database = loadData(filePath);
    vector<Classmate> filteredList = database;

    AppState currentState = MENU;
    float scrollY = 0;

    // UI State
    string searchBuffer = "";
    Classmate newUser;
    int activeInputIndex = -1;

    while (!WindowShouldClose()) {
        float wheel = GetMouseWheelMove();
        if (wheel != 0) scrollY += wheel * 20;
        if (scrollY > 0) scrollY = 0;

        BeginDrawing();
        ClearBackground(BG_COLOR);

        // Header
        DrawRectangle(0, 0, SCREEN_WIDTH, 80, CARD_COLOR);
        DrawRectangle(0, 79, SCREEN_WIDTH, 1, BORDER_COLOR); // Separator line
        DrawTextStyled("Team Finder", 40, 25, 32, PRIMARY_COLOR);
        
        if (currentState != MENU) {
            if (GuiButton({ SCREEN_WIDTH - 150, 20, 120, 40 }, "Back Home")) {
                currentState = MENU;
                scrollY = 0;
                activeInputIndex = -1;
                database = loadData(filePath);
            }
        }

        switch (currentState) {
            case MENU: {
                float centerX = (SCREEN_WIDTH - 400) / 2.0f;
                
                DrawTextStyled("Welcome back! What would you like to do?", centerX, 150, 24, TEXT_DARK);

                if (GuiButton({ centerX, 220, 400, 70 }, "View All Classmates")) {
                    currentState = VIEW_ALL;
                    filteredList = database;
                }
                if (GuiButton({ centerX, 310, 400, 70 }, "Search by Skill")) {
                    currentState = SEARCH;
                    filteredList.clear();
                }
                if (GuiButton({ centerX, 400, 400, 70 }, "Register (Join Team)")) {
                    currentState = SIGNUP;
                }
                if (GuiButton({ centerX, 550, 400, 50 }, "Exit Application")) {
                    CloseWindow();
                    return 0;
                }
            } break;

            case VIEW_ALL: {
                DrawTextStyled("All Registered Students", 50, 100, 24, TEXT_DARK);
                
                BeginScissorMode(0, 140, SCREEN_WIDTH, SCREEN_HEIGHT - 140);
                int yOffset = 150 + (int)scrollY;
                for (const auto& person : database) {
                    DrawClassmateCard(person, 50, (float)yOffset);
                    yOffset += 145;
                }
                EndScissorMode();
            } break;

            case SEARCH: {
                DrawTextStyled("Search Database", 50, 100, 24, TEXT_DARK);
                
                bool isActive = (activeInputIndex == 100);
                if (GuiTextBox({ 250, 95, 400, 45 }, searchBuffer, isActive, "Type a skill (e.g. C++, Design)...")) {
                    activeInputIndex = 100;
                } else if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                    if (!CheckCollisionPointRec(GetMousePosition(), { 250, 95, 400, 45 }))
                        if (activeInputIndex == 100) activeInputIndex = -1;
                }

                if (GuiButton({ 670, 95, 100, 45 }, "Search")) {
                    filteredList.clear();
                    string keyword = toLower(searchBuffer);
                    for (const auto& c : database) {
                        if (toLower(c.skillTag).find(keyword) != string::npos || 
                            toLower(c.generalSkill).find(keyword) != string::npos ||
                            toLower(c.name).find(keyword) != string::npos) {
                            filteredList.push_back(c);
                        }
                    }
                }

                BeginScissorMode(0, 160, SCREEN_WIDTH, SCREEN_HEIGHT - 160);
                int yOffset = 170 + (int)scrollY;
                
                if (filteredList.empty() && !searchBuffer.empty()) {
                     DrawTextStyled("No matches found.", 300, 300, 20, TEXT_LIGHT);
                }

                for (const auto& person : filteredList) {
                    DrawClassmateCard(person, 50, (float)yOffset);
                    yOffset += 145;
                }
                EndScissorMode();
            } break;

            case SIGNUP: {
                DrawTextStyled("Create Your Profile", 50, 100, 24, TEXT_DARK);

                const int startX = 50;
                int startY = 150;
                int spacing = 70;

                auto DrawField = [&](const char* label, string& val, int index) {
                    DrawTextStyled(label, (float)startX, (float)startY + (index * spacing), 18, TEXT_DARK);
                    bool active = (activeInputIndex == index);
                    if (GuiTextBox({ startX + 200.0f, (float)startY + (index * spacing) - 5, 500, 40 }, val, active, "Click to type...")) {
                        activeInputIndex = index;
                    }
                };

                DrawField("Student ID", newUser.id, 0);
                DrawField("Full Name", newUser.name, 1);
                DrawField("Email Address", newUser.email, 2);
                DrawField("Availability", newUser.availability, 3);
                DrawField("Preferences", newUser.preferences, 4);
                DrawField("Preferred Role", newUser.teamRole, 5);
                DrawField("Tech Skills", newUser.skillTag, 6);
                DrawField("Soft Skills", newUser.generalSkill, 7);

                if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                     bool clickedAny = false;
                     for(int i=0; i<8; i++) {
                         Rectangle r = { startX + 200.0f, (float)startY + (i * spacing) - 5, 500, 40 };
                         if (CheckCollisionPointRec(GetMousePosition(), r)) clickedAny = true;
                     }
                     if (!clickedAny) activeInputIndex = -1;
                }

                if (GuiButton({ 350, 700, 250, 45 }, "Submit Profile")) {
                    if (!newUser.name.empty() && !newUser.id.empty()) {
                        appendUser(filePath, newUser);
                        newUser = Classmate(); 
                        currentState = MENU;
                    }
                }
            } break;
        }

        EndDrawing();
    }

    UnloadFont(appFont); // Clean up memory
    CloseWindow();
    return 0;
}