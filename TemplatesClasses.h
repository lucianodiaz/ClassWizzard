#pragma once
#include <unordered_map>
#include <string>
#include <vector>

static const char* HEADER_ACTOR_TEMPLATE = R"(
#pragma once
#include <MadFramework.h>

<NAMESPACE_OPEN>
class <CLASS_NAME> : public <BASE> {
public:
    <CLASS_NAME>();

    void Start() override;
    void Update(float deltaTime) override;
};
<NAMESPACE_CLOSE>
)";

static const char* SOURCE_ACTOR_TEMPLATE = R"(
#include "<HEADER_FILE>"

<NAMESPACE_OPEN>
<CLASS_NAME>::<CLASS_NAME>() 
{
    // TODO
}

void <CLASS_NAME>::Start() 
{
    // TODO
}

void <CLASS_NAME>::Update(float deltaTime) 
{
    // TODO
}
<NAMESPACE_CLOSE>
)";


static const char* HEADER_COMPONENT_TEMPLATE = R"(
#pragma once
#include <MadFramework.h>

<NAMESPACE_OPEN>
struct <CLASS_NAME> : public <BASE> 
{
    <CLASS_NAME>();
   

};
<NAMESPACE_CLOSE>
)";


static const char* HEADER_SYSTEM_TEMPLATE = R"(
#pragma once
#include <MadFramework.h>

<NAMESPACE_OPEN>
class <CLASS_NAME> : public <BASE><YOUR COMPONENT> {
public:
    <CLASS_NAME>(std::unique_ptr<ECSManager>& ecs);

    //void Render(sf::RenderWindow& window)override; //Uncomment if the system needs to render something
protected:
    void UpdateEntities(float deltaTime) override;

 
    std::unique_ptr<ECSManager>& m_ecs; //Don't remove this line
};
<NAMESPACE_CLOSE>
)";

static const char* SOURCE_SYSTEM_TEMPLATE = R"(
#include "<HEADER_FILE>"

<NAMESPACE_OPEN>
<CLASS_NAME>::<CLASS_NAME>System() 
{
    // TODO
}

void <CLASS_NAME>::UpdateEntities(float deltaTime) 
{
   // TODO
}
<NAMESPACE_CLOSE>
)";

static const char* HEADER_USERWIDGET_TEMPLATE = R"(
#pragma once
#include <MadFramework.h>

<NAMESPACE_OPEN>
class <CLASS_NAME> : public <BASE> {
public:
    <CLASS_NAME>();

    void OnConstruct() override;
    void Update(float deltaTime) override;

};
<NAMESPACE_CLOSE>
)";

static const char* SOURCE_USERWIDGET_TEMPLATE = R"(
#include "<HEADER_FILE>"

<NAMESPACE_OPEN>
<CLASS_NAME>::<CLASS_NAME>() 
{
    // TODO
}

void <CLASS_NAME>::OnConstruct()
{
    // TODO
}
void <CLASS_NAME>::Update(float deltaTime) 
{
    // TODO
}

<NAMESPACE_CLOSE>
)";

static const char* HEADER_SCENE_TEMPLATE = R"(
#pragma once
#include <MadFramework.h>

<NAMESPACE_OPEN>
class <CLASS_NAME> : public <BASE> {
public:
    <CLASS_NAME>();

    void OnLoad() override;
    void OnUnload() override;
    void OnSceneEnter() override;
    void OnSceneExit() override;
    void Update(float deltaTime) override;
    bool CanTransition() const override;

};
<NAMESPACE_CLOSE>
)";

static const char* SOURCE_SCENE_TEMPLATE = R"(
#include "<HEADER_FILE>"

<NAMESPACE_OPEN>
<CLASS_NAME>::<CLASS_NAME>() 
{
    // TODO
}

void <CLASS_NAME>::OnLoad() 
{
    // TODO
}
void <CLASS_NAME>::OnUnload() 
{
    // TODO
}
void <CLASS_NAME>::OnSceneEnter() 
{
    // TODO
}
void <CLASS_NAME>::OnSceneExit() 
{
    // TODO
}
bool <CLASS_NAME>::CanTransition() const
{
  
    return true; // TODO
}
void <CLASS_NAME>::Update(float deltaTime) 
{
    // TODO
}

<NAMESPACE_CLOSE>
)";


static const char* HEADER_SCENE_TRANSITION_TEMPLATE = R"(
#pragma once
#include <MadFramework.h>

<NAMESPACE_OPEN>
class <CLASS_NAME> : public <BASE> {
public:
    <CLASS_NAME>();

    void OnStart() override;
    void Update(float deltaTime) override;
    bool IsFinished() const override;
    void OnEnd() override;

};
<NAMESPACE_CLOSE>
)";

static const char* SOURCE_SCENE_TRANSITION_TEMPLATE = R"(
#include "<HEADER_FILE>"

<NAMESPACE_OPEN>
<CLASS_NAME>::<CLASS_NAME>() 
{
    // TODO
}

void <CLASS_NAME>::OnStart() 
{
    // TODO
}
void <CLASS_NAME>::OnEnd() 
{
    // TODO
}
bool <CLASS_NAME>::IsFinished() 
{
  
    return true; // TODO
}
void <CLASS_NAME>::Update(float deltaTime) 
{
    // TODO
}

<NAMESPACE_CLOSE>
)";


static const std::unordered_map<std::string, std::vector<const char*>> classTemplates =
{
        {"Actor", {HEADER_ACTOR_TEMPLATE, SOURCE_ACTOR_TEMPLATE}},
	    {"IComponent", {HEADER_COMPONENT_TEMPLATE}},
        {"System", {HEADER_SYSTEM_TEMPLATE, SOURCE_SYSTEM_TEMPLATE}},
		{"UserWidget", {HEADER_USERWIDGET_TEMPLATE, SOURCE_USERWIDGET_TEMPLATE}},
		{"IScene", {HEADER_SCENE_TEMPLATE, SOURCE_SCENE_TEMPLATE}},
		{"ISceneTransition", {HEADER_SCENE_TRANSITION_TEMPLATE, SOURCE_SCENE_TRANSITION_TEMPLATE}}
};