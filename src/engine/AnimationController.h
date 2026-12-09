#pragma once
#include <cmath>
#include <string>
#include "core/EventLog.h"
#include "engine/LayoutEngine.h"

class AnimationController
{
	int cachedIds[MAX_LAYOUT_NODES];
	float startX[MAX_LAYOUT_NODES];
	float startY[MAX_LAYOUT_NODES];
	float midX[MAX_LAYOUT_NODES];
	float midY[MAX_LAYOUT_NODES];
	float currentX[MAX_LAYOUT_NODES];
	float currentY[MAX_LAYOUT_NODES];
	float targetX[MAX_LAYOUT_NODES];
	float targetY[MAX_LAYOUT_NODES];
	int nodeHighlightMode[MAX_LAYOUT_NODES];
	int cachedCount;
	bool hasDoubleRotationStage;

	int currentEventIndex;
	int totalEvents;
	float eventTimer;
	float eventStepDuration;
	float playbackSpeed;
	float tweenProgress;
	bool paused;
	bool active;

	int activeVisitNodeId;
	int activeCompareNodeId;
	int activeCompareResult;
	int activeRotatePivotId;
	int activeRotateType;
	int activeAlertNodeId;
	int activeInsertNodeId;
	int activeSwapNodeA;
	int activeSwapNodeB;
	int activeUpdatedNodeId;
	int activeDuplicateNodeId;

public:
	AnimationController();

	void capturePreOperationPositions(const LayoutEngine& layout);
	void startOperationAnimation(const LayoutEngine& newLayout, const EventLog& log);
	void snapToTarget(const LayoutEngine& layout);
	void replay(const LayoutEngine& layout, const EventLog& log);

	void update(float dt, const EventLog& log);

	void togglePause();
	void setPaused(bool isPaused);
	bool isPaused() const;
	bool isAnimating() const;

	void stepForward(const EventLog& log);
	void stepBackward(const EventLog& log);
	void setScrubberProgress(float progress01, const EventLog& log);
	float getScrubberProgress() const;

	void setPlaybackSpeed(float speed);
	float getPlaybackSpeed() const;

	int getCurrentEventIndex() const;
	int getTotalEvents() const;

	bool getAnimatedPosition(int nodeId, float& outX, float& outY) const;
	int getNodeHighlightMode(int nodeId) const;
	int getActiveVisitNodeId() const;
	int getActiveCompareNodeId() const;
	int getActiveCompareResult() const;
	int getActiveRotatePivotId() const;
	int getActiveRotateType() const;
	int getActiveAlertNodeId() const;
	int getActiveInsertNodeId() const;
	int getActiveSwapNodeA() const;
	int getActiveSwapNodeB() const;
	int getActiveUpdatedNodeId() const;
	int getActiveDuplicateNodeId() const;

	std::string formatEventDescription(const AVLTreeEvent* ev, const LayoutEngine& layout) const;

private:
	float computeEventProgress() const;
	void clearTransientHighlights();
	void applyEventStateUpTo(int index, const EventLog& log);
	void updateInterpolatedPositions();
	float easeInOutCubic(float t) const;
};

class HeapAnimationController
{
	int preValues[MAX_LAYOUT_NODES];
	int preTotalSize;
	int preHeapSize;

	int postValues[MAX_LAYOUT_NODES];
	int postTotalSize;
	int postHeapSize;

	int displayValues[MAX_LAYOUT_NODES];
	int displayTotalSize;
	int displayHeapSize;

	int currentEventIndex;
	int totalEvents;
	float eventTimer;
	float eventStepDuration;
	float playbackSpeed;
	float swapTween01;
	bool paused;
	bool active;

	int activeCompareA;
	int activeCompareB;
	int activeSwapA;
	int activeSwapB;
	int activeHeapifyIndex;
	int activeExtractIndex;
	int activeMarkSortedIndex;
	bool sortCompleteActive;

public:
	HeapAnimationController();

	void capturePreOperationState(const MaxHeap& heap);
	void startOperationAnimation(const MaxHeap& postHeap, const HeapEventLog& log);
	void snapToFinal(const MaxHeap& heap);
	void replay(const HeapEventLog& log);

	void update(float dt, const HeapEventLog& log);

	void togglePause();
	void setPaused(bool isPaused);
	bool isPaused() const;
	bool isAnimating() const;

	void stepForward(const HeapEventLog& log);
	void stepBackward(const HeapEventLog& log);
	void setScrubberProgress(float progress01, const HeapEventLog& log);
	float getScrubberProgress() const;

	void setPlaybackSpeed(float speed);
	float getPlaybackSpeed() const;

	int getCurrentEventIndex() const;
	int getTotalEvents() const;

	const int* getDisplayValues() const;
	int getDisplayTotalSize() const;
	int getDisplayHeapSize() const;

	int getActiveCompareA() const;
	int getActiveCompareB() const;
	int getActiveSwapA() const;
	int getActiveSwapB() const;
	float getSwapTween01() const;
	bool isSwapAnimating() const;
	int getActiveHeapifyIndex() const;
	int getActiveExtractIndex() const;
	int getActiveMarkSortedIndex() const;
	bool isSortCompleteActive() const;

	std::string formatEventDescription(const HeapEvent* ev) const;

private:
	void rebuildDisplayStateAt(int eventIdx, const HeapEventLog& log);
	float easeInOutCubic(float t) const;
};
