#include "viewport.hpp"
#include "sprite.hpp"

Viewport::Viewport() {
	clearColor[0] = 0.2f;
	clearColor[1] = 0.18f;
	clearColor[2] = 0.22f;
	clearColor[3] = 1.f;

	lineColor[0] = 1.f;
	lineColor[1] = 1.f;
	lineColor[2] = 0.f;
	lineColor[3] = 1.f;
}
Viewport::~Viewport() {
	glDeleteBuffers(1, &EBO);
	glDeleteBuffers(1, &VBO);
	glDeleteVertexArrays(1, &VAO);

	glDeleteProgram(spriteProgram);
	glDeleteProgram(lineProgram);
	glDeleteProgram(circleProgram);
}
void Viewport::initializeOpenGL() {
	// shaders
	const char* vertexSource               = b::embed<"resources/vertex.glsl">().data();
	const char* lineFragmentSource         = b::embed<"resources/line.glsl">().data();
	const char* spriteFragmentSource       = b::embed<"resources/fragment.glsl">().data();
	const char* circleFragmentShaderSource = b::embed<"resources/circle.glsl">().data();
	spriteProgram = createShaderProgram(vertexSource, spriteFragmentSource);
	lineProgram   = createShaderProgram(vertexSource, lineFragmentSource);
	circleProgram = createShaderProgram(vertexSource, circleFragmentShaderSource);

	// mesh
	float vertices[] = {
		// X  Y     Z    U    V
		0.5f, 0.5f, 0.f, 1.f, 0.f,
		0.5f, -0.5f, 0.f, 1.f, 1.f,
		-0.5f, -0.5f, 0.f, 0.f, 1.f,
		-0.5f, 0.5f, 0.f, 0.f, 0.f
	};
	unsigned int indices[] = {
		0, 1, 3,
		1, 2, 3
	};

	glGenVertexArrays(1, &VAO);
	glGenBuffers(1, &VBO);
	glGenBuffers(1, &EBO);
	glBindVertexArray(VAO);

	glBindBuffer(GL_ARRAY_BUFFER, VBO);
	glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

	// position
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
	glEnableVertexAttribArray(0);
	// texcoord
	glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));
	glEnableVertexAttribArray(1);
}

void splitPolygon(Sprite& sprite, int* selectedPolygon, const Eigen::Vector2f& l1, const Eigen::Vector2f& l2) {
	// setup split
	std::vector<Eigen::Vector2f> polygonPoints;
	std::vector<uint8_t> isIntersectionPoints; // 0 normal 1 entry 2 exit
	bool isEntryPoint = true;
	int intersections = 0;

	Collider& coll = sprite.colliders.at(*selectedPolygon);
	// get original properties
	std::string physicsMaterialAssetPath = coll.physicsMaterialAssetPath;
	SoundMaterial soundMaterial = coll.soundMaterial;
	bool isCustomHitSound = coll.isCustomHitSound;
	std::string customHitSoundName = coll.customHitSoundName;
	bool isSolid = coll.isSolid;
	uint8_t r = coll.r;
	uint8_t g = coll.g;
	uint8_t b = coll.b;

	// get intersections
	for (unsigned int i = 0; i < coll.points.size(); i++) {
		polygonPoints.push_back(coll.points.at(i));
		isIntersectionPoints.push_back(0);
		Eigen::Vector2f intersection;
		unsigned int second = (i + 1) % coll.points.size();
		if (lineIntersection(coll.points.at(i), coll.points.at(second), l1, l2, intersection)) {
			polygonPoints.push_back(intersection);
			isIntersectionPoints.push_back(isEntryPoint ? 1 : 2);
			isEntryPoint = !isEntryPoint;
			intersections++;
		}
	}
	if (intersections != 2) return;
	for (unsigned int j = 0; j < polygonPoints.size(); j++) {
		if (!isIntersectionPoints.at(j)) continue;
		bool isSubPoly = true;
		sprite.colliders.push_back({
			{},
			physicsMaterialAssetPath,
			soundMaterial,
			isCustomHitSound,
			customHitSoundName,
			isSolid,
			r, g, b
		});
		for (unsigned int i = 0; i < polygonPoints.size(); i++) {
			bool oldIsSubPoly = isSubPoly;
			if (isIntersectionPoints.at((i + j) % isIntersectionPoints.size()) != 0 && !oldIsSubPoly) isSubPoly = true;
			if (!isSubPoly) continue;
			if (isIntersectionPoints.at((i + j) % isIntersectionPoints.size()) != 0 && oldIsSubPoly) isSubPoly = false;
			sprite.colliders.at(sprite.colliders.size() - 1).points.push_back(polygonPoints.at((i + j) % isIntersectionPoints.size()));
		}
	}
	sprite.colliders.erase(sprite.colliders.begin() + *selectedPolygon);
	bool doesLastPolygonHaveMorePoints = sprite.colliders.at(sprite.colliders.size() - 1).points.size() > sprite.colliders.at(sprite.colliders.size() - 2).points.size();

	*selectedPolygon = static_cast<int>(sprite.colliders.size()) - (doesLastPolygonHaveMorePoints ? 1 : 2);
}
Eigen::Vector2f transformVec2WithMat4(const Eigen::Vector2f& v, const Eigen::Matrix4f& m) {
	const Eigen::Vector4f H = m * Eigen::Vector4f(v.x(), v.y(), 0.f, 1.f);
	if (std::abs(H.w()) < 1e-6f) {
		return H(Eigen::seqN(0, 2));
	}
	return H(Eigen::seqN(0, 2)) / H.w();
}
void Viewport::render(int width, int height, ColliderWorkshop & cw, ImGuiIO & io, const Eigen::Vector2f & clipSpaceMouse, double scrollY) {
	float aspect = static_cast<float>(width) / static_cast<float>(height);

	// center camera if c pressed
	if (ImGui::IsKeyPressed(ImGuiKey_C)) {
		viewBounds = {-5.f, -5.f, 5.f, 5.f};
	}
	// ========== camera movement ===============
	float correctedViewHeight = viewBounds.getWidth() / aspect;
	float currentViewCenterY = (viewBounds.minY + viewBounds.maxY) * 0.5f;
	viewBounds.minY = currentViewCenterY - correctedViewHeight * 0.5f;
	viewBounds.maxY = currentViewCenterY + correctedViewHeight * 0.5f;
	float worldMouseX = std::lerp(viewBounds.minX, viewBounds.maxX, clipSpaceMouse.x() * 0.5f + 0.5f);
	float worldMouseY = std::lerp(viewBounds.minY, viewBounds.maxY, clipSpaceMouse.y() * 0.5f + 0.5f);
	if (ImGui::IsWindowHovered()) {
		// press middle button to start moving
		if (ImGui::IsMouseClicked(ImGuiMouseButton_Middle)) {
			isPanning = true;
			panStartWorldMouseX = worldMouseX;
			panStartWorldMouseY = worldMouseY;
		}
		// zoom camera
		float zoomScale = std::powf(1.1f, static_cast<float>(-scrollY));
		viewBounds.minX = std::lerp(worldMouseX, viewBounds.minX, zoomScale);
		viewBounds.maxX = std::lerp(worldMouseX, viewBounds.maxX, zoomScale);
		viewBounds.minY = std::lerp(worldMouseY, viewBounds.minY, zoomScale);
		viewBounds.maxY = std::lerp(worldMouseY, viewBounds.maxY, zoomScale);
	}
	if (isPanning) {
		// move from worldmousex, to startworldmousex
		viewBounds.minX += panStartWorldMouseX - worldMouseX;
		viewBounds.maxX += panStartWorldMouseX - worldMouseX;
		viewBounds.minY += panStartWorldMouseY - worldMouseY;
		viewBounds.maxY += panStartWorldMouseY - worldMouseY;
	}
	// releases
	if (ImGui::IsMouseReleased(ImGuiMouseButton_Middle)) isPanning = false;

	float screenToWorldScale = viewBounds.getWidth() / static_cast<float>(width);

	// ======= keybinds =========
	if (ImGui::IsKeyPressed(ImGuiKey_F)) {
		currentSprite = realMod(currentSprite + 1, static_cast<int>(cw.sprites.size()));
		selectedPolygon = 0;
	}
	if (ImGui::IsKeyPressed(ImGuiKey_D)) {
		currentSprite = realMod(currentSprite - 1, static_cast<int>(cw.sprites.size()));
		selectedPolygon = 0;
	}
	if (ImGui::IsKeyPressed(ImGuiKey_RightArrow) && currentSprite >= 0 && currentSprite < static_cast<int>(cw.sprites.size())) {
		selectedPolygon = (selectedPolygon + 1) % static_cast<int>(cw.sprites[currentSprite].colliders.size());
	}
	if (ImGui::IsKeyPressed(ImGuiKey_LeftArrow) && currentSprite >= 0 && currentSprite < static_cast<int>(cw.sprites.size())) {
		selectedPolygon = realMod(selectedPolygon - 1, static_cast<int>(cw.sprites[currentSprite].colliders.size()));
	}

	// start splitting polygon if right click
	if (ImGui::IsMouseClicked(ImGuiMouseButton_Right)) {
		polygonSplitStart = {worldMouseX, worldMouseY};
		isDrawingSplitLine = true;
	}
	// generate polygon if g
	if (ImGui::IsKeyPressed(ImGuiKey_G) && currentSprite >= 0 && currentSprite < static_cast<int>(cw.sprites.size())) {
		Sprite& sprite = cw.sprites[currentSprite];
		selectedPolygon = 0;

		// generate
		std::vector<std::vector<Eigen::Vector2f>> paths;
		if (!ImGui::IsKeyDown(ImGuiKey_LeftCtrl)) {
			if (ImGui::IsKeyDown(ImGuiKey_LeftShift)) {
				// square
				paths = Collider::generateSquareFromRect(sprite.rect);
			} else {
				// detect edge and simplify
				paths = Collider::generateCollidersFromImage(sprite.image, sprite.rect, cw.colliderAlphaThreshold);

				for (std::vector<Eigen::Vector2f>& path : paths) {
					Collider::simplifyPath(path, cw.douglasPeuckerEpsilon, cw.colliderSmoothSteps);
				}
			}
		}

		// add collider for every generated path
		sprite.colliders.clear();

		// get average color
		uint8_t avgR = 127, avgG = 127, avgB = 127;
		if (!paths.empty()) {
			float weight = 0.f;
			float averageR = 0.f;
			float averageG = 0.f;
			float averageB = 0.f;
			for (int y = static_cast<int>(sprite.rect.minY); y < static_cast<int>(sprite.rect.maxY); y += 5) {
				for (int x = static_cast<int>(sprite.rect.minX); x < static_cast<int>(sprite.rect.maxX); x += 5) {
					float r, g, b, a;
					sprite.image->getNormalizedPixelRGBA(x, y, &r, &g, &b, &a);
					averageR += r * a;
					averageG += g * a;
					averageB += b * a;
					weight += a;
				}
			}
			if (weight < 0.00001f) {
				weight = 1.f;
			}
			avgR = static_cast<uint8_t>(averageR / weight * 255.f);
			avgG = static_cast<uint8_t>(averageG / weight * 255.f);
			avgB = static_cast<uint8_t>(averageB / weight * 255.f);
		}
		for (std::vector<Eigen::Vector2f>& path : paths) {
			sprite.colliders.emplace_back(
				path,
				cw.defaultPhysicsMaterialAssetPath,
				cw.defaultSoundMaterial,
				cw.defaultIsCustomHitSound,
				cw.defaultCustomHitSoundName,
				cw.defaultIsSolid,
				128, 128, 128
				);
			Collider& coll = sprite.colliders.back();

			// transform correctly
			float invPixelsPerUnit = 1.f / sprite.pixelsPerUnit;
			float halfWidth = sprite.getWidth() / 2.f;
			float halfHeight = sprite.getHeight() / 2.f;
			std::ranges::for_each(coll.points, [&](Eigen::Vector2f& point){
				point.x() =  point.x() * invPixelsPerUnit - halfWidth;
				point.y() = -point.y() * invPixelsPerUnit + halfHeight;
			});

			// set hit color
			coll.r = avgR;
			coll.g = avgG;
			coll.b = avgB;
		}
	}

	// stop splitting polygon if right released
	if (ImGui::IsMouseReleased(ImGuiMouseButton_Right)) {
		isDrawingSplitLine = false;
		if (currentSprite >= 0 && currentSprite < static_cast<int>(cw.sprites.size()) &&
			selectedPolygon >= 0 && selectedPolygon < static_cast<int>(cw.sprites[currentSprite].colliders.size())) {
			splitPolygon(cw.sprites[currentSprite], &selectedPolygon, polygonSplitStart, polygonSplitEnd);
		}
	}
	if (isDrawingSplitLine) polygonSplitEnd = Eigen::Vector2f(worldMouseX, worldMouseY);


	Eigen::Matrix4f viewMatrix = createOrthographicProjectionMatrix(
		viewBounds.minX, viewBounds.maxX,
		viewBounds.minY, viewBounds.maxY,
		-1.f, 1.f);

	// polygon logic
	int closestPoint = -1;
	int closestLine = -1;
	if (currentSprite >= 0 && currentSprite < static_cast<int>(cw.sprites.size()) &&
		selectedPolygon >= 0 && selectedPolygon < static_cast<int>(cw.sprites[currentSprite].colliders.size())) {
		Sprite& sprite = cw.sprites[currentSprite];
		Collider& collider = sprite.colliders.at(selectedPolygon);

		int polygonPoints = static_cast<int>(collider.points.size());
		bool deleteMode = ImGui::IsKeyDown(ImGuiKey_LeftCtrl) && polygonPoints > 3 && draggingPoint == -1; // dont let delete points on triangles
		bool selectMode = ImGui::IsKeyDown(ImGuiKey_Space);

		// get closest point ================
		float closestDistance = 0.f;
		for (int j = 0; j < polygonPoints; j++) {
			float dist = (Eigen::Vector2f(worldMouseX, worldMouseY) - collider.points.at(j)).norm();
			if (dist < closestDistance || closestPoint == -1) {
				closestDistance = dist;
				closestPoint = j;
			}
		}

		// get closest line =====================
		float closestLineDistance = 0.f;
		for (int j = 0; j < polygonPoints; j++) {
			Eigen::Vector2f p1 = collider.points.at(j);
			Eigen::Vector2f p2 = collider.points.at((j + 1) % polygonPoints);

			float dist = distanceFromPointToLine(Eigen::Vector2f(worldMouseX, worldMouseY), p1, p2);
			float progress = getPointProgressAlongLine(Eigen::Vector2f(worldMouseX, worldMouseY), p1, p2);
			if ((dist < closestLineDistance || closestLine == -1) && progress >= 0.f && progress <= 1.f) {
				closestLineDistance = dist;
				closestLine = j;
			}
		}

		// start dragging point if clicked ==========
		if (ImGui::IsWindowHovered() && !selectMode && closestPoint != -1 && closestDistance < screenToWorldScale * pointSelectRadius) {
			if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
				if (deleteMode) {
					collider.points.erase(collider.points.begin() + closestPoint);

					polygonPoints--;
					closestPoint = -1;
				} else {
					draggingPoint = closestPoint;
					viewMatrix = createOrthographicProjectionMatrix(
						viewBounds.minX, viewBounds.maxX,
						viewBounds.minY, viewBounds.maxY,
						-1.f, 1.f);
					Eigen::Vector2f clipSpaceDraggingPoint = transformVec2WithMat4(collider.points.at(draggingPoint), viewMatrix);
					Eigen::Vector2f pixelSpaceDraggingPoint = Eigen::Vector2f(
						(clipSpaceDraggingPoint.x() * 0.5f + 0.5f) * static_cast<float>(width),
						(clipSpaceDraggingPoint.y() * 0.5f + 0.5f) * static_cast<float>(height)
					);
					Eigen::Vector2f pixelSpaceMouse = Eigen::Vector2f(
						(clipSpaceMouse.x() * 0.5f + 0.5f) * static_cast<float>(width),
						(clipSpaceMouse.y() * 0.5f + 0.5f) * static_cast<float>(height)
					);
					draggingPointScreenOffsetFromMouse = pixelSpaceDraggingPoint - pixelSpaceMouse;
				}
			}
		} else {
			closestPoint = -1;
		}
		// add point if press on line
		if (ImGui::IsWindowHovered() && !selectMode && !deleteMode && closestLine != -1 && closestLineDistance < screenToWorldScale * lineSelectDistance && closestPoint == -1 && draggingPoint == -1) {
			if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
				Eigen::Vector2f p1 = collider.points.at(closestLine);
				Eigen::Vector2f p2 = collider.points.at((closestLine + 1) % polygonPoints);
				float progress = getPointProgressAlongLine(Eigen::Vector2f(worldMouseX, worldMouseY), p1, p2);
				Eigen::Vector2f pointOnLine = Eigen::Vector2f(
					std::lerp(p1.x(), p2.x(), progress),
					std::lerp(p1.y(), p2.y(), progress)
					);
				collider.points.insert(collider.points.begin() + closestLine + 1, pointOnLine);
				closestPoint = closestLine + 1;
				draggingPoint = closestLine + 1;
				Eigen::Vector2f clipSpaceDraggingPoint = transformVec2WithMat4(collider.points.at(draggingPoint), viewMatrix);
				Eigen::Vector2f pixelSpaceDraggingPoint = Eigen::Vector2f(
					(clipSpaceDraggingPoint.x() * 0.5f + 0.5f) * static_cast<float>(width),
					(clipSpaceDraggingPoint.y() * 0.5f + 0.5f) * static_cast<float>(height)
					);
				Eigen::Vector2f pixelSpaceMouse = Eigen::Vector2f(
					(clipSpaceMouse.x() * 0.5f + 0.5f) * static_cast<float>(width),
					(clipSpaceMouse.y() * 0.5f + 0.5f) * static_cast<float>(height)
				);
				draggingPointScreenOffsetFromMouse = pixelSpaceDraggingPoint - pixelSpaceMouse;
				closestLine = -1;
				polygonPoints++;
			}
		} else {
			closestLine = -1;
		}

		// select polygon
		if (ImGui::IsWindowHovered() && ImGui::IsMouseClicked(ImGuiMouseButton_Left) && closestLine == -1 && closestPoint == -1) {
			for (int i = 0; i < static_cast<int>(sprite.colliders.size()); i++) {
				int howManyIntersections = 0;
				int polygonPoints = sprite.colliders.at(i).points.size();
				for (int j = 0; j < polygonPoints; j++) {
					Eigen::Vector2f intersection;
					if (lineIntersection(
						sprite.colliders.at(i).points.at(j),
						sprite.colliders.at(i).points.at((j + 1) % polygonPoints),
						{worldMouseX, worldMouseY},
						{worldMouseX + 100.f, worldMouseY},
						intersection
					)) {
						howManyIntersections++;
					}
				}
				if (howManyIntersections % 2 == 1) {
					selectedPolygon = i;
					break;
				}
			}
		}
	}

	if (closestPoint != -1) {
		handCursor = true;
	} else {
		handCursor = false;
	}


	if (ImGui::IsMouseReleased(ImGuiMouseButton_Left)) {
		draggingPoint = -1;
	}

	// drag point =======
	if (draggingPoint != -1 && currentSprite >= 0 && currentSprite < static_cast<int>(cw.sprites.size()) &&
		selectedPolygon >= 0 && selectedPolygon < static_cast<int>(cw.sprites[currentSprite].colliders.size())) {
		Eigen::Vector2f& draggingPointVector = cw.sprites[currentSprite].colliders.at(selectedPolygon).points.at(draggingPoint);
		draggingPointVector.x() = worldMouseX + draggingPointScreenOffsetFromMouse.x() * screenToWorldScale;
		draggingPointVector.y() = worldMouseY + draggingPointScreenOffsetFromMouse.y() * screenToWorldScale;
	}

	glViewport(0, 0, width, height);
	glClearColor(clearColor[0], clearColor[1], clearColor[2], clearColor[3]);
	glClear(GL_COLOR_BUFFER_BIT);

	viewMatrix = createOrthographicProjectionMatrix(viewBounds.minX, viewBounds.maxX, viewBounds.minY, viewBounds.maxY, -1.f, 1.f);



	// RENDER SPRITE
	if (currentSprite >= 0 && currentSprite < static_cast<int>(cw.sprites.size())) {
		const Sprite& sprite = cw.sprites[currentSprite];

		Eigen::Affine3f modelAffine = Eigen::Affine3f::Identity();
		modelAffine.scale(Eigen::Vector3f(sprite.getWidth(), sprite.getHeight(), 1.f));
		Eigen::Matrix4f model = modelAffine.matrix();

		Eigen::Matrix4f trans = viewMatrix * model;
		glUseProgram(spriteProgram);
		sprite.image->bindTexture();
		GLint transformLoc = glGetUniformLocation(spriteProgram, "transform");
		GLint boundsLoc = glGetUniformLocation(spriteProgram, "bounds");
		glUniformMatrix4fv(transformLoc, 1, GL_FALSE, trans.data());
		glUniform4f(
			boundsLoc,
			sprite.rect.minX / static_cast<float>(sprite.image->getWidth()),
			sprite.rect.minY / static_cast<float>(sprite.image->getHeight()),
			sprite.rect.maxX / static_cast<float>(sprite.image->getWidth()),
			sprite.rect.maxY / static_cast<float>(sprite.image->getHeight())
		);

		glBindVertexArray(VAO);
		glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, nullptr);


		// DRAW LINES
		for (unsigned int i = 0; i < sprite.colliders.size(); i++) {
			const Collider& coll = sprite.colliders.at(i);

			bool deleteMode = ImGui::IsKeyDown(ImGuiKey_LeftCtrl) && static_cast<int>(coll.points.size()) > 3 && draggingPoint == -1; // dont let delete points on triangles

			int polygonPoints = static_cast<int>(coll.points.size());
			for (int j = 0; j < polygonPoints; j++) {
				Eigen::Vector2f p1 = coll.points.at(j);
				Eigen::Vector2f p2 = coll.points.at((j + 1) % polygonPoints);

				bool isLineRed = i == selectedPolygon && deleteMode && (j == closestPoint || ((j + 1) % polygonPoints) == closestPoint);
				bool isLineClosest = i == selectedPolygon && j == closestLine;
				float r = lineColor[0];
				float g = lineColor[1];
				float b = lineColor[2];
				float a = lineColor[3];
				if (isLineClosest) {
					r = std::lerp(r, 1.f, 0.5f);
					g = std::lerp(g, 1.f, 0.5f);
					b = std::lerp(b, 1.f, 0.5f);
				}
				if (isLineRed) {
					r = 1.f;
					g = 0.f;
					b = 0.f;
				}
				if (i != selectedPolygon) {
					a *= 0.5f;
				}
				renderLine(
					p1, p2,
					isLineClosest ? screenToWorldScale * lineWidth * 1.5f : screenToWorldScale * lineWidth,
					screenToWorldScale,
					viewMatrix,
					r, g, b, a
				);

				// draw points
				bool isPointRed = i == selectedPolygon && deleteMode && j == closestPoint;
				bool isPointHovered = i == selectedPolygon && (j == draggingPoint || (j == closestPoint && draggingPoint == -1));
				float pr = lineColor[0];
				float pg = lineColor[1];
				float pb = lineColor[2];
				float pa = lineColor[3];
				if (isPointHovered) {
					pr = std::lerp(pr, 1.f, 0.5f);
					pg = std::lerp(pg, 1.f, 0.5f);
					pb = std::lerp(pb, 1.f, 0.5f);
				}
				if (isPointRed) {
					pr = 1.f;
					pg = 0.f;
					pb = 0.f;
				}
				if (i != selectedPolygon) {
					pa *= 0.5f;
				}
				renderCircle(
					p1,
					isPointHovered ? screenToWorldScale * pointRadius * 1.5f : screenToWorldScale * pointRadius,
					screenToWorldScale,
					viewMatrix,
					pr, pg, pb, pa
				);
			}
		}
	}

	// split line
	if (isDrawingSplitLine) {
		renderLine(polygonSplitStart, polygonSplitEnd, screenToWorldScale * lineWidth, screenToWorldScale, viewMatrix, 0.1f, 0.5f, 1.f, 1.f);
		renderCircle(polygonSplitStart, screenToWorldScale * pointRadius, screenToWorldScale, viewMatrix, 0.1f, 0.5f, 1.f, 1.f);
		renderCircle(polygonSplitEnd  , screenToWorldScale * pointRadius, screenToWorldScale, viewMatrix, 0.1f, 0.5f, 1.f, 1.f);
	}

	// point on line
	if (closestLine != -1 && currentSprite >= 0 && currentSprite < static_cast<int>(cw.sprites.size())) {
		const Collider& coll = cw.sprites[currentSprite].colliders.at(selectedPolygon);
		Eigen::Vector2f p1 = coll.points.at(closestLine);
		Eigen::Vector2f p2 = coll.points.at((closestLine + 1) % coll.points.size());
		float progress = getPointProgressAlongLine(Eigen::Vector2f(worldMouseX, worldMouseY), p1, p2);
		Eigen::Vector2f pointOnLine = Eigen::Vector2f(
			std::lerp(p1.x(), p2.x(), progress),
			std::lerp(p1.y(), p2.y(), progress));

		renderCircle(pointOnLine, screenToWorldScale * pointRadius, screenToWorldScale, viewMatrix, lineColor[0], lineColor[1], lineColor[2], 1.f);
	}
}

Eigen::Matrix4f getModelMatrixFromLine(const Eigen::Vector2f& start, const Eigen::Vector2f& end, float width) {
	Eigen::Affine3f transformation = Eigen::Affine3f::Identity();
	// translation
	transformation.translate(Eigen::Vector3f((start.x() + end.x()) / 2.f, (start.y() + end.y()) / 2.f, 0.f));
	// rotation
	float angle = std::atan2((end.x() - start.x()), (end.y() - start.y()));
	transformation.rotate(Eigen::AngleAxis<float>(angle, Eigen::Vector3f(0.f, 0.f, -1.f)));
	// scale
	float length = (end - start).norm();
	transformation.scale(Eigen::Vector3f(width, length, 1.f));

	return transformation.matrix();
}

void Viewport::renderLine(
	const Eigen::Vector2f& start,
	const Eigen::Vector2f& end,
	float width, float screenToWorldScale,
	const Eigen::Matrix4f& viewMatrix,
	float r, float g, float b, float a
	) {
	Eigen::Matrix4f model = getModelMatrixFromLine(start, end, width);

	Eigen::Matrix4f transformMatrix = viewMatrix * model;
	glUseProgram(lineProgram);
	GLint transformLoc = glGetUniformLocation(lineProgram, "transform");
	GLint colorLoc = glGetUniformLocation(lineProgram, "color");
	GLint widthLoc = glGetUniformLocation(lineProgram, "width");
	glUniformMatrix4fv(transformLoc, 1, GL_FALSE, transformMatrix.data());
	glUniform4f(colorLoc, r, g, b, a);
	glUniform1f(widthLoc, width / screenToWorldScale);

	glBindVertexArray(VAO);
	glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, nullptr);
}
void Viewport::renderCircle(
	const Eigen::Vector2f& center,
	float radius,
	float screenToWorldScale,
	const Eigen::Matrix4f& viewMatrix,
	float r, float g, float b, float a
	) {
	Eigen::Affine3f modelAffine = Eigen::Affine3f::Identity();
	modelAffine.translate(Eigen::Vector3f(center.x(), center.y(), 0.f));
	modelAffine.scale(Eigen::Vector3f(radius * 2.f, radius * 2.f, 1.f));
	Eigen::Matrix4f model = modelAffine.matrix();

	Eigen::Matrix4f trans = viewMatrix * model;
	glUseProgram(circleProgram);
	GLint transformLoc = glGetUniformLocation(circleProgram, "transform");
	GLint colorLoc = glGetUniformLocation(circleProgram, "color");
	GLint radiusLoc = glGetUniformLocation(circleProgram, "radius");
	glUniformMatrix4fv(transformLoc, 1, GL_FALSE, trans.data());
	glUniform4f(colorLoc, r, g, b, a);
	glUniform1f(radiusLoc, radius / screenToWorldScale);

	glBindVertexArray(VAO);
	glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, nullptr);
}