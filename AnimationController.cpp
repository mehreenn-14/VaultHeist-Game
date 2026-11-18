#include "AnimationController.h"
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
	}

	currentEventIndex = 0;
	totalEvents = 0;
	eventTimer = 0.0f;
	eventStepDuration = 0.32f;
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
	// removed: subtree highlight not implemented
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
				if (i != upperIdx && i != childIdx &&
					targetX[i] == startX[upperIdx] && targetY[i] == startY[upperIdx])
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
	tweenProgress = 0.0f;
	active = (totalEvents > 0);
	paused = false;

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
	for (int i = 0; i < cachedCount; i++)
	{
		const NodeVisualLayout* n = layout.getNodeAt(i);
		if (n != nullptr)
		{
			cachedIds[i] = n->id;
			startX[i] = n->x;
			startY[i] = n->y;
			currentX[i] = n->x;
			currentY[i] = n->y;
			targetX[i] = n->x;
			targetY[i] = n->y;
		}
	}
	tweenProgress = 1.0f;
	active = false;
	activeVisitNodeId = 0;
	activeCompareNodeId = 0;
	activeRotatePivotId = 0;
	activeRotateType = NONE;
	activeAlertNodeId = 0;
}

void AnimationController::replay(const LayoutEngine& layout, const EventLog& log)
{
	for (int i = 0; i < cachedCount; i++)
	{
		currentX[i] = startX[i];
		currentY[i] = startY[i];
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
	activeVisitNodeId = 0;
	activeCompareNodeId = 0;
	activeCompareResult = 0;
	activeRotatePivotId = 0;
	activeRotateType = NONE;
	activeAlertNodeId = 0;

	int count = log.getCount();
	if (count <= 0)
	{
		return;
	}
	if (index < 0) index = 0;
	if (index >= count) index = count - 1;

	for (int i = 0; i <= index; i++)
	{
		const AVLTreeEvent* ev = log.getEvent(i);
		if (ev == nullptr) continue;

		if (ev->type == EVENT_VISIT)
		{
			activeVisitNodeId = ev->nodeId;
		}
		else if (ev->type == EVENT_COMPARE)
		{
			activeCompareNodeId = ev->nodeId;
			activeCompareResult = ev->result;
		}
		else if (ev->type == EVENT_ROTATE)
		{
			activeRotatePivotId = ev->nodeId;
			activeRotateType = ev->rotation;
		}
		else if (ev->type == EVENT_BALANCE_ALERT)
		{
			activeAlertNodeId = ev->nodeId;
		}
		else if (ev->type == EVENT_DONE)
		{
			activeVisitNodeId = ev->nodeId;
		}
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
			tweenProgress += scaledDt * 2.2f;
			if (tweenProgress > 1.0f) tweenProgress = 1.0f;
		}

		if (currentEventIndex >= totalEvents - 1 && tweenProgress >= 1.0f && eventTimer >= eventStepDuration)
		{
			active = false;
		}
	}

	updateInterpolatedPositions();
}

void AnimationController::togglePause()
{
	paused = !paused;
}

void AnimationController::setPaused(bool isPaused)
{
	paused = isPaused;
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
		return "VISIT room " + nodeLabel + " (+1 alarm)";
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
