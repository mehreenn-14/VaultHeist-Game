#include "engine/AnimationController.h"
using namespace std;

AnimationController::AnimationController()
{
	cachedCount = 0;
	hasDoubleRotationStage = false;
	for (int i = 0; i < MAX_LAYOUT_NODES; i++)
	{
		cachedIds[i] = 0;
		startX[i] = 0.0f;
		startY[i] = 0.0f;
		midX[i] = 0.0f;
		midY[i] = 0.0f;
		currentX[i] = 0.0f;
		currentY[i] = 0.0f;
		targetX[i] = 0.0f;
		targetY[i] = 0.0f;
		nodeHighlightMode[i] = -1;
	}

	currentEventIndex = 0;
	totalEvents = 0;
	eventTimer = 0.0f;
	eventStepDuration = 0.50f;
	playbackSpeed = 1.0f;
	tweenProgress = 1.0f;
	paused = false;
	active = false;

	activeVisitNodeId = 0;
	activeCompareNodeId = 0;
	activeCompareResult = 0;
	activeRotatePivotId = 0;
	activeRotateType = NONE;
	activeAlertNodeId = 0;
	activeInsertNodeId = 0;
	activeSwapNodeA = 0;
	activeSwapNodeB = 0;
	activeUpdatedNodeId = 0;
	activeDuplicateNodeId = 0;
}

void AnimationController::clearTransientHighlights()
{
	activeVisitNodeId = 0;
	activeCompareNodeId = 0;
	activeCompareResult = 0;
	activeRotatePivotId = 0;
	activeRotateType = NONE;
	activeAlertNodeId = 0;
	activeInsertNodeId = 0;
	activeSwapNodeA = 0;
	activeSwapNodeB = 0;
	activeUpdatedNodeId = 0;
	activeDuplicateNodeId = 0;
}

float AnimationController::computeEventProgress() const
{
	if (totalEvents <= 1)
	{
		return 1.0f;
	}
	return static_cast<float>(currentEventIndex) / static_cast<float>(totalEvents - 1);
}

float AnimationController::easeInOutCubic(float t) const
{
	if (t <= 0.0f) return 0.0f;
	if (t >= 1.0f) return 1.0f;
	if (t < 0.5f)
	{
		return 4.0f * t * t * t;
	}
	float f = -2.0f * t + 2.0f;
	return 1.0f - (f * f * f) * 0.5f;
}

void AnimationController::capturePreOperationPositions(const LayoutEngine& layout)
{
	cachedCount = layout.getNodeCount();
	if (cachedCount > MAX_LAYOUT_NODES)
	{
		cachedCount = MAX_LAYOUT_NODES;
	}
	for (int i = 0; i < cachedCount; i++)
	{
		const NodeVisualLayout* n = layout.getNodeAt(i);
		if (n != nullptr)
		{
			cachedIds[i] = n->id;
			startX[i] = n->x;
			startY[i] = n->y;
			midX[i] = n->x;
			midY[i] = n->y;
			currentX[i] = n->x;
			currentY[i] = n->y;
			targetX[i] = n->x;
			targetY[i] = n->y;
		}
	}
}

void AnimationController::startOperationAnimation(const LayoutEngine& newLayout, const EventLog& log)
{
	int oldCount = cachedCount;
	int oldIds[MAX_LAYOUT_NODES];
	float oldX[MAX_LAYOUT_NODES];
	float oldY[MAX_LAYOUT_NODES];
	for (int i = 0; i < oldCount; i++)
	{
		oldIds[i] = cachedIds[i];
		oldX[i] = currentX[i];
		oldY[i] = currentY[i];
	}

	cachedCount = newLayout.getNodeCount();
	if (cachedCount > MAX_LAYOUT_NODES)
	{
		cachedCount = MAX_LAYOUT_NODES;
	}

	for (int i = 0; i < cachedCount; i++)
	{
		const NodeVisualLayout* n = newLayout.getNodeAt(i);
		if (n == nullptr) continue;

		cachedIds[i] = n->id;
		targetX[i] = n->x;
		targetY[i] = n->y;

		bool foundOld = false;
		for (int j = 0; j < oldCount; j++)
		{
			if (oldIds[j] == n->id)
			{
				startX[i] = oldX[j];
				startY[i] = oldY[j];
				currentX[i] = oldX[j];
				currentY[i] = oldY[j];
				foundOld = true;
				break;
			}
		}
		if (!foundOld)
		{
			startX[i] = n->x;
			startY[i] = n->y - 36.0f;
			currentX[i] = startX[i];
			currentY[i] = startY[i];
		}
		midX[i] = (startX[i] + targetX[i]) * 0.5f;
		midY[i] = (startY[i] + targetY[i]) * 0.5f;
		nodeHighlightMode[i] = -1;
	}

	// Check if log has a two-step double rotation (child EVENT_ROTATE has otherNodeId > 0)
	hasDoubleRotationStage = false;
	int childPivotId = 0;
	int upperPivotId = 0;
	for (int e = 0; e < log.getCount(); e++)
	{
		const AVLTreeEvent* ev = log.getEvent(e);
		if (ev != nullptr && ev->type == EVENT_ROTATE && ev->otherNodeId > 0)
		{
			hasDoubleRotationStage = true;
			childPivotId = ev->nodeId;
			upperPivotId = ev->otherNodeId;
			break;
		}
	}

	if (hasDoubleRotationStage)
	{
		int childIdx = -1;
		int upperIdx = -1;
		const NodeVisualLayout* upperLayout = newLayout.findNodeById(upperPivotId);
		int grandId = (upperLayout != nullptr) ? upperLayout->parentId : 0;
		for (int i = 0; i < cachedCount; i++)
		{
			if (cachedIds[i] == childPivotId) childIdx = i;
			if (cachedIds[i] == upperPivotId) upperIdx = i;
		}
		if (childIdx >= 0 && upperIdx >= 0)
		{
			// Stage 1 (0..0.5): upper pivot stays put; grandchild rises to childPivot's old slot; childPivot drops down
			midX[upperIdx] = startX[upperIdx];
			midY[upperIdx] = startY[upperIdx];
			midX[childIdx] = targetX[childIdx];
			midY[childIdx] = startY[childIdx] + 44.0f;
			for (int i = 0; i < cachedCount; i++)
			{
				if (grandId > 0 && cachedIds[i] == grandId && i != upperIdx && i != childIdx)
				{
					midX[i] = startX[childIdx];
					midY[i] = startY[childIdx];
				}
			}
		}
	}

	totalEvents = log.getCount();
	currentEventIndex = 0;
	eventTimer = 0.0f;
	paused = false;

	if (totalEvents <= 0)
	{
		tweenProgress = 1.0f;
		active = false;
		clearTransientHighlights();
		for (int i = 0; i < cachedCount; i++)
		{
			currentX[i] = targetX[i];
			currentY[i] = targetY[i];
		}
		return;
	}

	tweenProgress = 0.0f;
	active = true;
	applyEventStateUpTo(0, log);
}

void AnimationController::updateInterpolatedPositions()
{
	if (!hasDoubleRotationStage)
	{
		float eased = easeInOutCubic(tweenProgress);
		for (int i = 0; i < cachedCount; i++)
		{
			currentX[i] = startX[i] + (targetX[i] - startX[i]) * eased;
			currentY[i] = startY[i] + (targetY[i] - startY[i]) * eased;
		}
	}
	else
	{
		if (tweenProgress <= 0.5f)
		{
			float t1 = easeInOutCubic(tweenProgress * 2.0f);
			for (int i = 0; i < cachedCount; i++)
			{
				currentX[i] = startX[i] + (midX[i] - startX[i]) * t1;
				currentY[i] = startY[i] + (midY[i] - startY[i]) * t1;
			}
		}
		else
		{
			float t2 = easeInOutCubic((tweenProgress - 0.5f) * 2.0f);
			for (int i = 0; i < cachedCount; i++)
			{
				currentX[i] = midX[i] + (targetX[i] - midX[i]) * t2;
				currentY[i] = midY[i] + (targetY[i] - midY[i]) * t2;
			}
		}
	}
}

void AnimationController::snapToTarget(const LayoutEngine& layout)
{
	cachedCount = layout.getNodeCount();
	if (cachedCount > MAX_LAYOUT_NODES)
	{
		cachedCount = MAX_LAYOUT_NODES;
	}
	hasDoubleRotationStage = false;
	for (int i = 0; i < cachedCount; i++)
	{
		const NodeVisualLayout* n = layout.getNodeAt(i);
		if (n != nullptr)
		{
			cachedIds[i] = n->id;
			startX[i] = n->x;
			startY[i] = n->y;
			midX[i] = n->x;
			midY[i] = n->y;
			currentX[i] = n->x;
			currentY[i] = n->y;
			targetX[i] = n->x;
			targetY[i] = n->y;
			nodeHighlightMode[i] = -1;
		}
	}
	totalEvents = 0;
	currentEventIndex = 0;
	eventTimer = 0.0f;
	tweenProgress = 1.0f;
	paused = false;
	active = false;
	clearTransientHighlights();
}

void AnimationController::replay(const LayoutEngine& layout, const EventLog& log)
{
	for (int i = 0; i < cachedCount; i++)
	{
		currentX[i] = startX[i];
		currentY[i] = startY[i];
		nodeHighlightMode[i] = -1;
	}
	totalEvents = log.getCount();
	if (totalEvents > 0)
	{
		currentEventIndex = 0;
		eventTimer = 0.0f;
		tweenProgress = 0.0f;
		active = true;
		paused = false;
		applyEventStateUpTo(0, log);
	}
	else
	{
		snapToTarget(layout);
	}
}

void AnimationController::applyEventStateUpTo(int index, const EventLog& log)
{
	clearTransientHighlights();
	for (int i = 0; i < cachedCount; i++)
	{
		nodeHighlightMode[i] = -1;
	}

	int count = log.getCount();
	if (count <= 0)
	{
		return;
	}
	if (index < 0) index = 0;
	if (index >= count) index = count - 1;

	// Accumulate subtree highlight states up to current event index
	for (int i = 0; i <= index; i++)
	{
		const AVLTreeEvent* ev = log.getEvent(i);
		if (ev != nullptr && ev->type == EVENT_HIGHLIGHT_SUBTREE && ev->nodeId != 0)
		{
			for (int j = 0; j < cachedCount; j++)
			{
				if (cachedIds[j] == ev->nodeId)
				{
					nodeHighlightMode[j] = ev->mode;
					break;
				}
			}
		}
	}

	// Apply transient highlight for the exact current event only
	const AVLTreeEvent* cur = log.getEvent(index);
	if (cur == nullptr) return;

	if (cur->type == EVENT_VISIT)
	{
		activeVisitNodeId = cur->nodeId;
	}
	else if (cur->type == EVENT_COMPARE)
	{
		activeCompareNodeId = cur->nodeId;
		activeCompareResult = cur->result;
	}
	else if (cur->type == EVENT_INSERT)
	{
		activeInsertNodeId = cur->nodeId;
	}
	else if (cur->type == EVENT_SWAP_VALUE)
	{
		activeSwapNodeA = cur->nodeId;
		activeSwapNodeB = cur->otherNodeId;
	}
	else if (cur->type == EVENT_ROTATE)
	{
		activeRotatePivotId = cur->nodeId;
		activeRotateType = cur->rotation;
	}
	else if (cur->type == EVENT_UPDATE_HEIGHT || cur->type == EVENT_UPDATE_SIZE)
	{
		activeUpdatedNodeId = cur->nodeId;
	}
	else if (cur->type == EVENT_BALANCE_ALERT)
	{
		activeAlertNodeId = cur->nodeId;
	}
	else if (cur->type == EVENT_DUPLICATE)
	{
		activeDuplicateNodeId = cur->nodeId;
	}
}

void AnimationController::update(float dt, const EventLog& log)
{
	if (!active)
	{
		tweenProgress = 1.0f;
		for (int i = 0; i < cachedCount; i++)
		{
			currentX[i] = targetX[i];
			currentY[i] = targetY[i];
		}
		return;
	}

	if (!paused)
	{
		float scaledDt = dt * playbackSpeed;
		eventTimer += scaledDt;
		while (eventTimer >= eventStepDuration && currentEventIndex < totalEvents - 1)
		{
			eventTimer -= eventStepDuration;
			currentEventIndex++;
			applyEventStateUpTo(currentEventIndex, log);
		}

		if (totalEvents > 1)
		{
			float totalDuration = static_cast<float>(totalEvents - 1) * eventStepDuration;
			float elapsed = static_cast<float>(currentEventIndex) * eventStepDuration + eventTimer;
			tweenProgress = elapsed / totalDuration;
			if (tweenProgress > 1.0f) tweenProgress = 1.0f;
		}
		else
		{
			tweenProgress += scaledDt * 3.5f;
			if (tweenProgress > 1.0f) tweenProgress = 1.0f;
		}

		if (currentEventIndex >= totalEvents - 1 && tweenProgress >= 1.0f && eventTimer >= eventStepDuration)
		{
			active = false;
			clearTransientHighlights();
		}
	}

	updateInterpolatedPositions();
}

void AnimationController::togglePause()
{
	paused = !paused;
	if (!paused && totalEvents > 0 && currentEventIndex < totalEvents - 1)
	{
		active = true;
	}
}

void AnimationController::setPaused(bool isPaused)
{
	paused = isPaused;
	if (!paused && totalEvents > 0 && currentEventIndex < totalEvents - 1)
	{
		active = true;
	}
}

bool AnimationController::isPaused() const
{
	return paused;
}

bool AnimationController::isAnimating() const
{
	return active;
}

void AnimationController::stepForward(const EventLog& log)
{
	totalEvents = log.getCount();
	if (totalEvents <= 0) return;

	paused = true;
	active = true;
	if (currentEventIndex < totalEvents - 1)
	{
		currentEventIndex++;
	}
	eventTimer = 0.0f;
	tweenProgress = computeEventProgress();
	updateInterpolatedPositions();
	applyEventStateUpTo(currentEventIndex, log);
}

void AnimationController::stepBackward(const EventLog& log)
{
	totalEvents = log.getCount();
	if (totalEvents <= 0) return;

	paused = true;
	active = true;
	if (currentEventIndex > 0)
	{
		currentEventIndex--;
	}
	eventTimer = 0.0f;
	tweenProgress = computeEventProgress();
	updateInterpolatedPositions();
	applyEventStateUpTo(currentEventIndex, log);
}

void AnimationController::setScrubberProgress(float progress01, const EventLog& log)
{
	totalEvents = log.getCount();
	if (totalEvents <= 0) return;

	if (progress01 < 0.0f) progress01 = 0.0f;
	if (progress01 > 1.0f) progress01 = 1.0f;

	paused = true;
	active = true;
	eventTimer = 0.0f;
	if (totalEvents > 1)
	{
		currentEventIndex = static_cast<int>(progress01 * static_cast<float>(totalEvents - 1) + 0.5f);
		if (currentEventIndex < 0) currentEventIndex = 0;
		if (currentEventIndex >= totalEvents) currentEventIndex = totalEvents - 1;
	}
	else
	{
		currentEventIndex = 0;
	}
	tweenProgress = computeEventProgress();
	updateInterpolatedPositions();
	applyEventStateUpTo(currentEventIndex, log);
}

float AnimationController::getScrubberProgress() const
{
	return computeEventProgress();
}

void AnimationController::setPlaybackSpeed(float speed)
{
	if (speed < 0.25f) speed = 0.25f;
	if (speed > 3.0f) speed = 3.0f;
	playbackSpeed = speed;
}

float AnimationController::getPlaybackSpeed() const
{
	return playbackSpeed;
}

int AnimationController::getCurrentEventIndex() const
{
	return currentEventIndex;
}

int AnimationController::getTotalEvents() const
{
	return totalEvents;
}

bool AnimationController::getAnimatedPosition(int nodeId, float& outX, float& outY) const
{
	for (int i = 0; i < cachedCount; i++)
	{
		if (cachedIds[i] == nodeId)
		{
			outX = currentX[i];
			outY = currentY[i];
			return true;
		}
	}
	return false;
}

int AnimationController::getNodeHighlightMode(int nodeId) const
{
	for (int i = 0; i < cachedCount; i++)
	{
		if (cachedIds[i] == nodeId)
		{
			return nodeHighlightMode[i];
		}
	}
	return -1;
}

int AnimationController::getActiveVisitNodeId() const
{
	return activeVisitNodeId;
}

int AnimationController::getActiveCompareNodeId() const
{
	return activeCompareNodeId;
}

int AnimationController::getActiveCompareResult() const
{
	return activeCompareResult;
}

int AnimationController::getActiveRotatePivotId() const
{
	return activeRotatePivotId;
}

int AnimationController::getActiveRotateType() const
{
	return activeRotateType;
}

int AnimationController::getActiveAlertNodeId() const
{
	return activeAlertNodeId;
}

int AnimationController::getActiveInsertNodeId() const
{
	return activeInsertNodeId;
}

int AnimationController::getActiveSwapNodeA() const
{
	return activeSwapNodeA;
}

int AnimationController::getActiveSwapNodeB() const
{
	return activeSwapNodeB;
}

int AnimationController::getActiveUpdatedNodeId() const
{
	return activeUpdatedNodeId;
}

int AnimationController::getActiveDuplicateNodeId() const
{
	return activeDuplicateNodeId;
}

string AnimationController::formatEventDescription(const AVLTreeEvent* ev, const LayoutEngine& layout) const
{
	if (ev == nullptr)
	{
		return "";
	}

	const NodeVisualLayout* node = layout.findNodeById(ev->nodeId);
	string nodeLabel = (node != nullptr) ? ("[" + to_string(node->key) + "]") : ("#" + to_string(ev->nodeId));

	if (ev->type == EVENT_VISIT)
	{
		return "VISIT room " + nodeLabel;
	}
	else if (ev->type == EVENT_COMPARE)
	{
		string cmpSym = (ev->result < 0) ? "<" : ((ev->result > 0) ? ">" : "==");
		return "COMPARE " + to_string(ev->key) + " " + cmpSym + " room " + nodeLabel;
	}
	else if (ev->type == EVENT_INSERT)
	{
		return "INSERT key " + to_string(ev->key) + " at " + nodeLabel;
	}
	else if (ev->type == EVENT_UNLINK)
	{
		return "UNLINK key " + to_string(ev->key);
	}
	else if (ev->type == EVENT_SWAP_VALUE)
	{
		if (ev->parentId != 0)
		{
			return "MIRROR children of room [" + to_string(ev->key) + "]";
		}
		return "SWAP_VALUE " + to_string(ev->oldValue) + " <-> " + to_string(ev->newValue);
	}
	else if (ev->type == EVENT_ROTATE)
	{
		string rName = "NONE";
		if (ev->rotation == LL) rName = (ev->otherNodeId > 0) ? "1st Rot: Right (Child)" : "LL (Right)";
		else if (ev->rotation == RR) rName = (ev->otherNodeId > 0) ? "1st Rot: Left (Child)" : "RR (Left)";
		else if (ev->rotation == LR) rName = "2nd Rot: Right (LR Done)";
		else if (ev->rotation == RL) rName = "2nd Rot: Left (RL Done)";
		return "ROTATE " + rName + " at " + nodeLabel;
	}
	else if (ev->type == EVENT_UPDATE_HEIGHT)
	{
		return "HEIGHT " + nodeLabel + ": " + to_string(ev->oldValue) + " -> " + to_string(ev->newValue);
	}
	else if (ev->type == EVENT_UPDATE_SIZE)
	{
		return "SIZE " + nodeLabel + ": " + to_string(ev->oldValue) + " -> " + to_string(ev->newValue);
	}
	else if (ev->type == EVENT_BALANCE_ALERT)
	{
		return "ALERT! Room [" + to_string(ev->key) + "] BF=" + to_string(ev->result);
	}
	else if (ev->type == EVENT_HIGHLIGHT_SUBTREE)
	{
		string modeStr = (ev->mode == HIGHLIGHT_SKIPPED) ? "SKIPPED"
			: ((ev->mode == HIGHLIGHT_RESULT) ? "RESULT" : "VISITED");
		return "SUBTREE " + nodeLabel + " [" + modeStr + "]";
	}
	else if (ev->type == EVENT_DUPLICATE)
	{
		return "DUPLICATE key " + to_string(ev->key) + " rejected at " + nodeLabel;
	}
	else if (ev->type == EVENT_DONE)
	{
		return "DONE (tree size = " + to_string(ev->newValue) + ")";
	}
	return "EVENT " + to_string(ev->type);
}

// ---------------------------------------------------------------------------
// HeapAnimationController — Synchronised Tree + Array Step-by-Step Animator
// ---------------------------------------------------------------------------
HeapAnimationController::HeapAnimationController()
{
	for (int i = 0; i < MAX_LAYOUT_NODES; i++)
	{
		preValues[i] = 0;
		postValues[i] = 0;
		displayValues[i] = 0;
	}
	preTotalSize = 0;
	preHeapSize = 0;
	postTotalSize = 0;
	postHeapSize = 0;
	displayTotalSize = 0;
	displayHeapSize = 0;

	currentEventIndex = 0;
	totalEvents = 0;
	eventTimer = 0.0f;
	eventStepDuration = 0.36f;
	playbackSpeed = 1.0f;
	swapTween01 = 1.0f;
	paused = false;
	active = false;

	activeCompareA = -1;
	activeCompareB = -1;
	activeSwapA = -1;
	activeSwapB = -1;
	activeHeapifyIndex = -1;
	activeExtractIndex = -1;
	activeMarkSortedIndex = -1;
	sortCompleteActive = false;
}

float HeapAnimationController::easeInOutCubic(float t) const
{
	if (t <= 0.0f) return 0.0f;
	if (t >= 1.0f) return 1.0f;
	if (t < 0.5f) return 4.0f * t * t * t;
	float f = -2.0f * t + 2.0f;
	return 1.0f - (f * f * f) * 0.5f;
}

void HeapAnimationController::capturePreOperationState(const MaxHeap& heap)
{
	int n = heap.getTotalSize();
	if (n > MAX_LAYOUT_NODES) n = MAX_LAYOUT_NODES;
	preTotalSize = n;
	preHeapSize = (heap.getHeapSize() > n) ? n : heap.getHeapSize();
	for (int i = 0; i < n; i++)
	{
		preValues[i] = heap.getValueAt(i);
	}
}

void HeapAnimationController::snapToFinal(const MaxHeap& heap)
{
	int n = heap.getTotalSize();
	if (n > MAX_LAYOUT_NODES) n = MAX_LAYOUT_NODES;
	postTotalSize = n;
	postHeapSize = (heap.getHeapSize() > n) ? n : heap.getHeapSize();
	preTotalSize = n;
	preHeapSize = postHeapSize;
	displayTotalSize = n;
	displayHeapSize = postHeapSize;
	for (int i = 0; i < n; i++)
	{
		int v = heap.getValueAt(i);
		preValues[i] = v;
		postValues[i] = v;
		displayValues[i] = v;
	}

	totalEvents = 0;
	currentEventIndex = 0;
	eventTimer = 0.0f;
	swapTween01 = 1.0f;
	active = false;
	paused = false;

	activeCompareA = -1;
	activeCompareB = -1;
	activeSwapA = -1;
	activeSwapB = -1;
	activeHeapifyIndex = -1;
	activeExtractIndex = -1;
	activeMarkSortedIndex = -1;
	sortCompleteActive = false;
}

void HeapAnimationController::startOperationAnimation(const MaxHeap& postHeap, const HeapEventLog& log)
{
	int n = postHeap.getTotalSize();
	if (n > MAX_LAYOUT_NODES) n = MAX_LAYOUT_NODES;
	postTotalSize = n;
	postHeapSize = (postHeap.getHeapSize() > n) ? n : postHeap.getHeapSize();
	for (int i = 0; i < n; i++)
	{
		postValues[i] = postHeap.getValueAt(i);
	}

	totalEvents = log.getCount();
	if (totalEvents <= 0 || (preTotalSize == 0 && postTotalSize == 0))
	{
		snapToFinal(postHeap);
		return;
	}

	currentEventIndex = 0;
	eventTimer = 0.0f;
	swapTween01 = 0.0f;
	paused = false;
	active = true;
	rebuildDisplayStateAt(0, log);
}

void HeapAnimationController::replay(const HeapEventLog& log)
{
	totalEvents = log.getCount();
	if (totalEvents <= 0)
	{
		return;
	}
	currentEventIndex = 0;
	eventTimer = 0.0f;
	swapTween01 = 0.0f;
	paused = false;
	active = true;
	rebuildDisplayStateAt(0, log);
}

void HeapAnimationController::rebuildDisplayStateAt(int eventIdx, const HeapEventLog& log)
{
	// Start from captured pre-operation state
	displayTotalSize = preTotalSize;
	displayHeapSize = preHeapSize;
	for (int i = 0; i < preTotalSize; i++)
	{
		displayValues[i] = preValues[i];
	}

	activeCompareA = -1;
	activeCompareB = -1;
	activeSwapA = -1;
	activeSwapB = -1;
	activeHeapifyIndex = -1;
	activeExtractIndex = -1;
	activeMarkSortedIndex = -1;
	sortCompleteActive = false;

	int count = log.getCount();
	if (count <= 0)
	{
		displayTotalSize = postTotalSize;
		displayHeapSize = postHeapSize;
		for (int i = 0; i < postTotalSize; i++)
		{
			displayValues[i] = postValues[i];
		}
		return;
	}

	if (eventIdx < 0) eventIdx = 0;
	if (eventIdx >= count) eventIdx = count - 1;

	// Apply events strictly BEFORE eventIdx to get state entering eventIdx,
	// and apply non-swap events at eventIdx (for swaps, keep pre-swap values while tweening 0 -> 1!)
	for (int i = 0; i <= eventIdx; i++)
	{
		const HeapEvent* ev = log.getEvent(i);
		if (ev == nullptr) continue;

		bool isCurrent = (i == eventIdx);

		if (ev->type == HEAP_EVENT_BUILD)
		{
			if (ev->heapSize >= 0 && ev->heapSize <= displayTotalSize)
			{
				displayHeapSize = ev->heapSize;
			}
		}
		else if (ev->type == HEAP_EVENT_INSERT)
		{
			if (ev->indexA >= 0 && ev->indexA <= displayTotalSize && displayTotalSize < MAX_LAYOUT_NODES)
			{
				for (int k = displayTotalSize; k > ev->indexA; k--)
				{
					displayValues[k] = displayValues[k - 1];
				}
				displayValues[ev->indexA] = ev->value;
				displayTotalSize++;
				if (ev->heapSize >= 0 && ev->heapSize <= displayTotalSize) displayHeapSize = ev->heapSize;
			}
		}
		else if (ev->type == HEAP_EVENT_SWAP)
		{
			if (isCurrent && active && !paused)
			{
				// Keep pre-swap values in displayValues so renderer tweens A -> B and B -> A!
				activeSwapA = ev->indexA;
				activeSwapB = ev->indexB;
			}
			else
			{
				if (ev->indexA >= 0 && ev->indexA < displayTotalSize &&
					ev->indexB >= 0 && ev->indexB < displayTotalSize)
				{
					int tmp = displayValues[ev->indexA];
					displayValues[ev->indexA] = displayValues[ev->indexB];
					displayValues[ev->indexB] = tmp;
				}
				if (isCurrent)
				{
					activeSwapA = ev->indexA;
					activeSwapB = ev->indexB;
				}
			}
		}
		else if (ev->type == HEAP_EVENT_SIZE_CHANGE)
		{
			if (ev->newSize >= 0 && ev->newSize <= displayTotalSize)
			{
				displayHeapSize = ev->newSize;
			}
		}
		else if (ev->type == HEAP_EVENT_HEAPIFY_START)
		{
			activeHeapifyIndex = ev->indexA;
		}
		else if (ev->type == HEAP_EVENT_HEAPIFY_DONE)
		{
			if (!isCurrent) activeHeapifyIndex = -1;
			else activeHeapifyIndex = ev->indexA;
		}
		else if (ev->type == HEAP_EVENT_COMPARE)
		{
			if (isCurrent)
			{
				activeCompareA = ev->indexA;
				activeCompareB = ev->indexB;
			}
		}
		else if (ev->type == HEAP_EVENT_EXTRACT_MAX)
		{
			if (isCurrent)
			{
				activeExtractIndex = ev->indexA;
			}
		}
		else if (ev->type == HEAP_EVENT_MARK_SORTED)
		{
			if (isCurrent)
			{
				activeMarkSortedIndex = ev->indexA;
			}
		}
		else if (ev->type == HEAP_EVENT_SORT_COMPLETE)
		{
			if (isCurrent)
			{
				sortCompleteActive = true;
			}
		}
		else if (ev->type == HEAP_EVENT_DONE)
		{
			if (isCurrent)
			{
				displayTotalSize = postTotalSize;
				displayHeapSize = postHeapSize;
				for (int k = 0; k < postTotalSize; k++)
				{
					displayValues[k] = postValues[k];
				}
			}
		}
	}
}

void HeapAnimationController::update(float dt, const HeapEventLog& log)
{
	if (!active || paused || totalEvents <= 0)
	{
		return;
	}

	auto computeStepDur = [&](int idx) -> float {
		float d = eventStepDuration;
		const HeapEvent* ev = log.getEvent(idx);
		if (ev != nullptr)
		{
			if (ev->type == HEAP_EVENT_SWAP) d = eventStepDuration * 1.45f;
			else if (ev->type == HEAP_EVENT_HEAPIFY_START || ev->type == HEAP_EVENT_HEAPIFY_DONE ||
				ev->type == HEAP_EVENT_SIZE_CHANGE)
				d = eventStepDuration * 0.55f;
		}
		return (d > 0.001f) ? d : 0.001f;
	};

	eventTimer += dt * playbackSpeed;
	float stepDur = computeStepDur(currentEventIndex);

	while (active && eventTimer >= stepDur)
	{
		eventTimer -= stepDur;
		if (currentEventIndex + 1 < totalEvents)
		{
			currentEventIndex++;
			swapTween01 = 0.0f;
			rebuildDisplayStateAt(currentEventIndex, log);
			stepDur = computeStepDur(currentEventIndex);
		}
		else
		{
			active = false;
			eventTimer = 0.0f;
			swapTween01 = 1.0f;
			displayTotalSize = postTotalSize;
			displayHeapSize = postHeapSize;
			for (int i = 0; i < postTotalSize; i++)
			{
				displayValues[i] = postValues[i];
			}
			activeCompareA = -1;
			activeCompareB = -1;
			activeSwapA = -1;
			activeSwapB = -1;
			activeHeapifyIndex = -1;
			activeExtractIndex = -1;
			activeMarkSortedIndex = -1;
			sortCompleteActive = false;
			return;
		}
	}

	float rawT = eventTimer / stepDur;
	if (rawT < 0.0f) rawT = 0.0f;
	if (rawT > 1.0f) rawT = 1.0f;
	swapTween01 = easeInOutCubic(rawT);
}

void HeapAnimationController::togglePause()
{
	paused = !paused;
	if (!paused && totalEvents > 0 && currentEventIndex < totalEvents - 1)
	{
		active = true;
	}
}

void HeapAnimationController::setPaused(bool isPaused)
{
	paused = isPaused;
	if (!paused && totalEvents > 0 && currentEventIndex < totalEvents - 1)
	{
		active = true;
	}
}

bool HeapAnimationController::isPaused() const
{
	return paused;
}

bool HeapAnimationController::isAnimating() const
{
	return active;
}

void HeapAnimationController::stepForward(const HeapEventLog& log)
{
	totalEvents = log.getCount();
	if (totalEvents <= 0) return;
	paused = true;
	if (currentEventIndex + 1 < totalEvents)
	{
		currentEventIndex++;
	}
	if (currentEventIndex >= totalEvents) currentEventIndex = totalEvents - 1;
	active = (currentEventIndex < totalEvents - 1);
	eventTimer = 0.0f;
	swapTween01 = 1.0f;
	rebuildDisplayStateAt(currentEventIndex, log);
}

void HeapAnimationController::stepBackward(const HeapEventLog& log)
{
	totalEvents = log.getCount();
	if (totalEvents <= 0) return;
	paused = true;
	if (currentEventIndex > 0)
	{
		currentEventIndex--;
	}
	if (currentEventIndex < 0) currentEventIndex = 0;
	active = (currentEventIndex < totalEvents - 1);
	eventTimer = 0.0f;
	swapTween01 = 1.0f;
	rebuildDisplayStateAt(currentEventIndex, log);
}

void HeapAnimationController::setScrubberProgress(float progress01, const HeapEventLog& log)
{
	totalEvents = log.getCount();
	if (totalEvents <= 0) return;
	if (progress01 < 0.0f) progress01 = 0.0f;
	if (progress01 > 1.0f) progress01 = 1.0f;
	paused = true;
	currentEventIndex = static_cast<int>(progress01 * static_cast<float>(totalEvents - 1) + 0.5f);
	if (currentEventIndex < 0) currentEventIndex = 0;
	if (currentEventIndex >= totalEvents) currentEventIndex = totalEvents - 1;
	active = (currentEventIndex < totalEvents - 1);
	eventTimer = 0.0f;
	swapTween01 = 1.0f;
	rebuildDisplayStateAt(currentEventIndex, log);
}

float HeapAnimationController::getScrubberProgress() const
{
	if (totalEvents <= 1) return 1.0f;
	return static_cast<float>(currentEventIndex) / static_cast<float>(totalEvents - 1);
}

void HeapAnimationController::setPlaybackSpeed(float speed)
{
	if (speed < 0.25f) speed = 0.25f;
	if (speed > 3.0f) speed = 3.0f;
	playbackSpeed = speed;
}

float HeapAnimationController::getPlaybackSpeed() const
{
	return playbackSpeed;
}

int HeapAnimationController::getCurrentEventIndex() const
{
	return currentEventIndex;
}

int HeapAnimationController::getTotalEvents() const
{
	return totalEvents;
}

const int* HeapAnimationController::getDisplayValues() const
{
	return displayValues;
}

int HeapAnimationController::getDisplayTotalSize() const
{
	return displayTotalSize;
}

int HeapAnimationController::getDisplayHeapSize() const
{
	return displayHeapSize;
}

int HeapAnimationController::getActiveCompareA() const { return activeCompareA; }
int HeapAnimationController::getActiveCompareB() const { return activeCompareB; }
int HeapAnimationController::getActiveSwapA() const { return activeSwapA; }
int HeapAnimationController::getActiveSwapB() const { return activeSwapB; }
float HeapAnimationController::getSwapTween01() const { return swapTween01; }
bool HeapAnimationController::isSwapAnimating() const { return active && !paused && activeSwapA >= 0 && activeSwapB >= 0 && swapTween01 < 1.0f; }
int HeapAnimationController::getActiveHeapifyIndex() const { return activeHeapifyIndex; }
int HeapAnimationController::getActiveExtractIndex() const { return activeExtractIndex; }
int HeapAnimationController::getActiveMarkSortedIndex() const { return activeMarkSortedIndex; }
bool HeapAnimationController::isSortCompleteActive() const { return sortCompleteActive; }

string HeapAnimationController::formatEventDescription(const HeapEvent* ev) const
{
	if (ev == nullptr)
	{
		return "";
	}
	switch (ev->type)
	{
	case HEAP_EVENT_BUILD:
		if (ev->indexA < 0)
		{
			return "HEAP_BUILD (n=" + to_string(ev->heapSize) + ")";
		}
		return "HEAP_BUILD start parent [" + to_string(ev->indexA) + "] (n=" + to_string(ev->heapSize) + ")";
	case HEAP_EVENT_COMPARE:
	{
		string op = (ev->result > 0) ? ">" : (ev->result < 0 ? "<" : "=");
		return "COMPARE [" + to_string(ev->indexB) + "]=" + to_string(ev->prevValueB) +
			" " + op + " [" + to_string(ev->indexA) + "]=" + to_string(ev->prevValueA);
	}
	case HEAP_EVENT_SWAP:
	{
		string why = "swap";
		if (ev->reason == HEAP_SWAP_BUILD) why = "build";
		else if (ev->reason == HEAP_SWAP_SIFT_DOWN) why = "siftDown";
		else if (ev->reason == HEAP_SWAP_SIFT_UP) why = "siftUp";
		else if (ev->reason == HEAP_SWAP_EXTRACT) why = "extract";
		else if (ev->reason == HEAP_SWAP_MANUAL) why = "manual";
		return "HEAP_SWAP [" + to_string(ev->indexA) + "]=" + to_string(ev->prevValueA) +
			" <-> [" + to_string(ev->indexB) + "]=" + to_string(ev->prevValueB) + " (" + why + ")";
	}
	case HEAP_EVENT_HEAPIFY_START:
		return "HEAPIFY_START at [" + to_string(ev->indexA) + "] (heapSize=" + to_string(ev->heapSize) + ")";
	case HEAP_EVENT_HEAPIFY_DONE:
		return "HEAPIFY_DONE at [" + to_string(ev->indexA) + "] (heapSize=" + to_string(ev->heapSize) + ")";
	case HEAP_EVENT_EXTRACT_MAX:
		return "EXTRACT_MAX val=" + to_string(ev->value) + " from root [0] (size=" + to_string(ev->heapSize) + ")";
	case HEAP_EVENT_MARK_SORTED:
		return "MARK_SORTED [" + to_string(ev->indexA) + "] = " + to_string(ev->value);
	case HEAP_EVENT_SIZE_CHANGE:
		return "HEAP_SIZE_CHANGE " + to_string(ev->oldSize) + " -> " + to_string(ev->newSize);
	case HEAP_EVENT_INSERT:
		return "INSERT val=" + to_string(ev->value) + " at [" + to_string(ev->indexA) + "]";
	case HEAP_EVENT_SORT_COMPLETE:
		return "HEAP_SORT_COMPLETE (" + to_string(ev->value) + " items sorted!)";
	case HEAP_EVENT_DONE:
		return "DONE (active heap = " + to_string(ev->heapSize) + ")";
	default:
		return "HEAP_EVENT " + to_string(ev->type);
	}
}
