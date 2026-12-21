#pragma once
#include "../SceneBase.h"

enum class ResultType
{
	Clear,
	Failed
};

class Result : public SceneBase
{
public:
	Result();
	~Result();

	void SetResultType(ResultType type);

	void Init() override;
	void Load() override;
	void Start() override;
	void Step() override;
	void Update() override;
	void Draw() override;
	void Fin() override;

private:
	ResultType m_ResultType;

	void DrawBackground();
	void DrawHeader();
	void DrawResultTitle();
	void DrawQuestInfo();
	void DrawOperationGuide();
};