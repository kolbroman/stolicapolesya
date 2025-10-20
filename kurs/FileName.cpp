#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <vector>
#include <string>
#include <iostream>
#include <cmath>
#include <unordered_set>
#include <map>
#include <algorithm>
#include <random>
#include <chrono>
#include <windows.h>
using namespace sf;
using namespace std;
struct ContentItem {
	wstring text;
	string imagePath;
};
struct Question {
	wstring questionText;
	vector<wstring> options;
	int correctAnswerIndex;
};
struct Card {
	int id = 0;
	Texture* faceTexture = nullptr;
	Sprite sprite;
	bool isFlipped = false;
	bool isMatched = false;
};
const int FONT_SIZE = 42;
enum AppState {
	LOADING,
	MAIN_MENU,
	sec_istoria,
	sec_mesta,
	sec_kultura,
	sec_ludi,
	sec_test,
	sec_igra,
	sec_nastroiki
};
bool drawTest(RenderWindow&, const Font&, Vector2i, bool, float,
	float&, Sound&, vector<Question>&, size_t&, int&, bool&, int&,
	bool&);
bool drawGame(RenderWindow&, const Font&, Vector2i, bool, float,
	float, float&, Sound&, vector<Card>&, map<string, Texture>&,
	Texture&, int&, int&, bool&, vector<int>&, Clock&);
float smoothScale(float current, float target, float speed = 0.1f) {
	return current + (target - current) * speed;
}
class Menu {
private:
	vector<Text> items;
	Font font;
	vector<float> currentScales;
	float width, height;
	unordered_set<size_t> hoveredIndexes;
	SoundBuffer hoverBuffer;
	Sound hoverSound;
public:
	Menu(const vector<wstring>& options, float screenWidth, float
		screenHeight) : width(screenWidth), height(screenHeight) {
		if (!font.loadFromFile("Dejavusans.ttf")) {
			cerr << "Ошибка загрузки шрифта" << endl; }
				if (!hoverBuffer.loadFromFile("Звуки/hover.wav")) {
					cerr <<
						"Ошибка загрузки звука" << endl;
				}
			hoverSound.setBuffer(hoverBuffer);
			hoverSound.setVolume(100);
			float totalHeight = options.size() * (FONT_SIZE + 30);
			float startY = (height - totalHeight) / 2.0f + 40;
			for (size_t i = 0; i < options.size(); ++i) {
				Text item;
				item.setFont(font);
				item.setString(options[i]);
				item.setCharacterSize(FONT_SIZE);
				item.setOutlineColor(Color::Black);gig
				item.setOutlineThickness(2);
				item.setFillColor(Color::White);
				FloatRect bounds = item.getLocalBounds();
				item.setOrigin(bounds.width / 2, bounds.height / 2);
				item.setPosition(width / 2.0f, startY + i * (FONT_SIZE + 30));
				items.push_back(item);
				currentScales.push_back(1.f);
			}
		}
		void draw(RenderWindow & window, Vector2i mousePos, bool
			mouseClicked, AppState & state, RenderWindow & appWindow) {
			Text title;
			title.setFont(font);
			title.setString(L"Столица Полесья");
			title.setCharacterSize(54);
			title.setFillColor(Color::White);
			title.setOutlineColor(Color::Black);
			title.setOutlineThickness(3);
			FloatRect titleBounds = title.getLocalBounds();
			title.setOrigin(titleBounds.width / 2, titleBounds.height / 2);
			title.setPosition(width / 2.f, 80);
			window.draw(title);
			for (size_t i = 0; i < items.size(); ++i) {
				Text& item = items[i];
				FloatRect bounds = item.getGlobalBounds();
				Vector2f itemPos = item.getPosition();
				FloatRect hitbox(itemPos.x - bounds.width / 2, itemPos.y -
					bounds.height / 2, bounds.width, bounds.height);
				bool hovered = hitbox.contains((float)mousePos.x,
					(float)mousePos.y);
				float targetScale = hovered ? 1.1f : 1.0f;
				currentScales[i] = smoothScale(currentScales[i], targetScale);
				item.setScale(currentScales[i], currentScales[i]);
				item.setFillColor(hovered ? Color(0, 100, 0) : Color::Red);
				if (hovered && !hoveredIndexes.count(i)) {
					hoverSound.play();
					hoveredIndexes.insert(i);
				}
				else if (!hovered) {
					hoveredIndexes.erase(i);
				}
				if (hovered && mouseClicked) {
					wstring text = item.getString();
					if (text == L"История") state = sec_istoria;
					else if (text == L"Достопримечательности") state =
						sec_mesta;
					else if (text == L"Культура") state = sec_kultura;
					else if (text == L"Известные люди") state = sec_ludi;
					else if (text == L"Тест") state = sec_test;
					else if (text == L"Игра") state = sec_igra;
					else if (text == L"Справка") {
						ShellExecuteW(NULL, L"open", L"столица.chm", NULL,
							NULL, SW_SHOWNORMAL);
					}
					else if (text == L"Настройки") state = sec_nastroiki;
					else if (text == L"Выход") exit(0);
				}
				window.draw(item);
			}
		}
		SoundBuffer& getBuffer() { return hoverBuffer; }
	};
	bool drawSection(RenderWindow& window, const wstring& title, const
		Font& font,
		Vector2i mousePos, bool mouseClicked, float width, float&
		backScale,
		Sound& hoverSound, float& scrollOffset, const
		vector<ContentItem>& content,
		const map<string, Texture>& images) {
		static bool wasHovered = false;
		Text backButton(L"← Назад", font, 36);
		backButton.setFillColor(Color(200, 200, 200));
		backButton.setOutlineColor(Color::Black);
		backButton.setOutlineThickness(2);
		backButton.setPosition(50, 30);
		bool hovered =
			backButton.getGlobalBounds().contains((float)mousePos.x,
				(float)mousePos.y);
		if (hovered && !wasHovered) {
			hoverSound.play(); wasHovered =
				true;
		}
		else if (!hovered) { wasHovered = false; }
		backScale = smoothScale(backScale, hovered ? 1.1f : 1.0f);
		backButton.setScale(backScale, backScale);
		if (hovered) backButton.setFillColor(Color(0, 100, 0));
		window.draw(backButton);
		Text titleText(title, font, 48);
		titleText.setFillColor(Color::White);
		titleText.setOutlineColor(Color::Black);
		titleText.setOutlineThickness(2);
		titleText.setPosition((width - titleText.getLocalBounds().width) / 2.0f,
			100 - scrollOffset);
		if (titleText.getPosition().y > -50 && titleText.getPosition().y <
			window.getSize().y)
			window.draw(titleText);
		float y = 180.f;
		for (const auto& item : content) {
			float currentY = y - scrollOffset;
			if (!item.imagePath.empty()) {
				auto it = images.find(item.imagePath);
				if (it != images.end()) {
					Sprite sprite(it->second);
					sprite.setOrigin(it->second.getSize().x / 2.0f, 0);
					sprite.setPosition(width / 2.0f, currentY);
					if (currentY > -float(it->second.getSize().y) && currentY <
						window.getSize().y) window.draw(sprite);
					y += it->second.getSize().y + 20;
				}
			}
			else {
				Text lineText(item.text, font, 28);
				lineText.setFillColor(Color::White);
				lineText.setOutlineColor(Color::Black);
				lineText.setOutlineThickness(1);
				lineText.setOrigin(lineText.getLocalBounds().width / 2, 0);
				lineText.setPosition(width / 2, currentY);
				if (currentY > -50 && currentY < window.getSize().y)
					window.draw(lineText);
				y += 40;
			}
		}
		return hovered && mouseClicked;
	}
	bool drawSettings(RenderWindow& window, const Font& font,
		Vector2i mousePos, bool mouseClicked, float width, float& backScale,
		Sound& hoverSound, bool& musicEnabled, Music& music) {
		static bool wasHoveredBack = false, wasHoveredMusic = false;
		Text backButton(L"← Назад", font, 36);
		backButton.setFillColor(Color(200, 200, 200));
		backButton.setOutlineColor(Color::Black);
		backButton.setOutlineThickness(2);
		backButton.setPosition(50, 30);
		bool hoveredBack =
			backButton.getGlobalBounds().contains((float)mousePos.x,
				(float)mousePos.y);
		if (hoveredBack && !wasHoveredBack) {
			hoverSound.play();
			wasHoveredBack = true;
		}
		else if (!hoveredBack) wasHoveredBack = false;
		backScale = smoothScale(backScale, hoveredBack ? 1.1f : 1.0f);
		backButton.setScale(backScale, backScale);
		if (hoveredBack) backButton.setFillColor(Color(0, 100, 0));
		window.draw(backButton);
		Text musicButton(musicEnabled ? L"Музыка: Вкл" : L"Музыка:Выкл", font, 36);
			musicButton.setFillColor(Color::White);
		musicButton.setOutlineColor(Color::Black);
		musicButton.setOutlineThickness(2);
		FloatRect mb = musicButton.getLocalBounds();
		musicButton.setOrigin(mb.width / 2, mb.height / 2);
		musicButton.setPosition(width / 2, 200);
		bool hoveredMusic =
			musicButton.getGlobalBounds().contains((float)mousePos.x,
				(float)mousePos.y);
		if (hoveredMusic && !wasHoveredMusic) {
			hoverSound.play();
			wasHoveredMusic = true;
		}
		else if (!hoveredMusic) wasHoveredMusic = false;
		float scaleMusic = smoothScale(musicButton.getScale().x,
			hoveredMusic ? 1.1f : 1.0f);
		musicButton.setScale(scaleMusic, scaleMusic);
		if (hoveredMusic) musicButton.setFillColor(Color(0, 100, 0));
		window.draw(musicButton);
		if (hoveredBack && mouseClicked) return true;
		if (hoveredMusic && mouseClicked) {
			musicEnabled = !musicEnabled;
			if (musicEnabled) music.play(); else music.pause();
		}
		return false;
	}
	bool drawTest(RenderWindow& window, const Font& font, Vector2i
		mousePos, bool mouseClicked, float width, float& backScale, Sound&
		hoverSound, vector<Question>& questions, size_t&
		currentQuestionIndex, int& score, bool& answerChosen, int&
		chosenAnswerIndex, bool& testFinished) {
		static bool wasHoveredBack = false, wasHoveredNext = false,
			wasHoveredRestart = false;
		static vector<bool> wasHoveredOption(4, false);
		Text backButton(L"← Назад", font, 36);
		backButton.setFillColor(Color(200, 200, 200));
		backButton.setOutlineColor(Color::Black);
		backButton.setOutlineThickness(2);
		backButton.setPosition(50, 30);
		bool hoveredBack =
			backButton.getGlobalBounds().contains((float)mousePos.x,
				(float)mousePos.y);
		if (hoveredBack && !wasHoveredBack) {
			hoverSound.play();
			wasHoveredBack = true;
		}
		else if (!hoveredBack) wasHoveredBack = false;
		backScale = smoothScale(backScale, hoveredBack ? 1.1f : 1.0f);
		backButton.setScale(backScale, backScale);
		if (hoveredBack) backButton.setFillColor(Color(0, 100, 0));
		window.draw(backButton);
		if (hoveredBack && mouseClicked) {
			currentQuestionIndex = 0; score = 0; answerChosen = false;
			chosenAnswerIndex = -1; testFinished = false;
			return true;
		}
		if (testFinished) {
			Text resultText(L"Тест завершен!", font, 48);
			resultText.setFillColor(Color::White);
			resultText.setOutlineColor(Color::Black);
			resultText.setOutlineThickness(2);
			resultText.setOrigin(resultText.getLocalBounds().width / 2,
				resultText.getLocalBounds().height / 2);
			resultText.setPosition(width / 2, 200);
			Text scoreText(L"Ваш результат: " + to_wstring(score) + L" из "
				+ to_wstring(questions.size()), font, 40);
			scoreText.setFillColor(Color::White);
			scoreText.setOutlineColor(Color::Black);
			scoreText.setOutlineThickness(2);
			scoreText.setOrigin(scoreText.getLocalBounds().width / 2,
				scoreText.getLocalBounds().height / 2);
			scoreText.setPosition(width / 2, 300);
			window.draw(resultText); window.draw(scoreText);
			Text restartButton(L"Начать заново", font, 42);
			restartButton.setOrigin(restartButton.getLocalBounds().width / 2,
				restartButton.getLocalBounds().height / 2);
			restartButton.setPosition(width / 2, 450);
			bool hoveredRestart =
				restartButton.getGlobalBounds().contains((float)mousePos.x,
					(float)mousePos.y);
			if (hoveredRestart && !wasHoveredRestart) {
				hoverSound.play();
				wasHoveredRestart = true;
			}
			else if (!hoveredRestart) wasHoveredRestart = false;
			restartButton.setScale(smoothScale(restartButton.getScale().x,
				hoveredRestart ? 1.1f : 1.0f), smoothScale(restartButton.getScale().y,
					hoveredRestart ? 1.1f : 1.0f));
			restartButton.setFillColor(hoveredRestart ? Color(0, 100, 0) :
				Color::White);
			restartButton.setOutlineColor(Color::Black);
			restartButton.setOutlineThickness(2);
			window.draw(restartButton);
			if (hoveredRestart && mouseClicked) {
				currentQuestionIndex = 0; score = 0; answerChosen = false;
				chosenAnswerIndex = -1; testFinished = false;
			}
		}
		else {
			Question& q = questions[currentQuestionIndex];
			Text questionText(q.questionText, font, 38);
			questionText.setFillColor(Color::White);
			questionText.setOutlineColor(Color::Black);
			questionText.setOutlineThickness(2);
			questionText.setOrigin(questionText.getLocalBounds().width / 2,
				questionText.getLocalBounds().height / 2);
			questionText.setPosition(width / 2, 150);
			window.draw(questionText);
			Text progressText(L"Вопрос " + to_wstring(currentQuestionIndex
				+ 1) + L"/" + to_wstring(questions.size()) + L" | Счет: " +
				to_wstring(score), font, 30);
			progressText.setFillColor(Color(220, 220, 220));
			progressText.setPosition(width -
				progressText.getLocalBounds().width - 50, 30);
			window.draw(progressText);
			float startY = 300;
			for (size_t i = 0; i < q.options.size(); ++i) {
				Text optionText(q.options[i], font, 32);
				optionText.setOrigin(optionText.getLocalBounds().width / 2,
					optionText.getLocalBounds().height / 2);
				optionText.setPosition(width / 2, startY + i * 80);
				bool hoveredOption =
					optionText.getGlobalBounds().contains((float)mousePos.x,
						(float)mousePos.y);
				if (!answerChosen) {
					if (hoveredOption && !wasHoveredOption[i]) {
						hoverSound.play(); wasHoveredOption[i] = true;
					}
					else if (!hoveredOption) wasHoveredOption[i] = false;
					optionText.setScale(smoothScale(optionText.getScale().x,
						hoveredOption ? 1.05f : 1.0f), smoothScale(optionText.getScale().y,
							hoveredOption ? 1.05f : 1.0f));
					optionText.setFillColor(hoveredOption ? Color(0, 100, 0) :
						Color::White);
					if (hoveredOption && mouseClicked) {
						answerChosen = true; chosenAnswerIndex =
							static_cast<int>(i);
						if (i == q.correctAnswerIndex) score++;
					}
				}
				else {
					if (i == q.correctAnswerIndex)
						optionText.setFillColor(Color::Green);
					else if (i == chosenAnswerIndex)
						optionText.setFillColor(Color::Red);
					else optionText.setFillColor(Color(128, 128, 128));
				}
				optionText.setOutlineColor(Color::Black);
				optionText.setOutlineThickness(1.5f);
				window.draw(optionText);
			}
			if (answerChosen) {
				Text nextButton(L"Продолжить →", font, 42);
				nextButton.setOrigin(nextButton.getLocalBounds().width / 2,
					nextButton.getLocalBounds().height / 2);
				nextButton.setPosition(width / 2, startY + q.options.size() * 80);
				bool hoveredNext =
					nextButton.getGlobalBounds().contains((float)mousePos.x,
						(float)mousePos.y);
				if (hoveredNext && !wasHoveredNext) {
					hoverSound.play();
					wasHoveredNext = true;
				}
				else if (!hoveredNext) wasHoveredNext = false;
				nextButton.setScale(smoothScale(nextButton.getScale().x,
					hoveredNext ? 1.1f : 1.0f), smoothScale(nextButton.getScale().y,
						hoveredNext ? 1.1f : 1.0f));
				nextButton.setFillColor(hoveredNext ? Color(0, 100, 0) :
					Color::White);
				nextButton.setOutlineColor(Color::Black);
				nextButton.setOutlineThickness(2);
				window.draw(nextButton);
				if (hoveredNext && mouseClicked) {
					if (currentQuestionIndex + 1 < questions.size()) {
						currentQuestionIndex++; answerChosen = false;
						chosenAnswerIndex = -1;
						fill(wasHoveredOption.begin(), wasHoveredOption.end(),
							false);
					}
					else {
						testFinished = true;
					}
				}
			}
		}
		return false;
	}
	bool drawGame(RenderWindow& window, const Font& font, Vector2i
		mousePos, bool mouseClicked, float width, float height, float&
		backScale, Sound& hoverSound, vector<Card>& cards, map<string,
		Texture>& cardFaceTextures, Texture& cardBackTexture, int&
		movesCount, int& pairsFound, bool& gameWon, vector<int>&
		flippedCardIndices, Clock& flipClock) {
		static bool wasHoveredBack = false, wasHoveredRestart = false,
			needsReset = true;
		if (needsReset) {
			cards.clear(); movesCount = 0; pairsFound = 0; gameWon = false;
			flippedCardIndices.clear();
			int id_counter = 0;
			for (auto const& pair : cardFaceTextures) {
				for (int i = 0; i < 2; ++i) {
					cards.push_back({ id_counter,
&cardFaceTextures[pair.first] });
				}
				id_counter++;
			}
			shuffle(cards.begin(), cards.end(),
				default_random_engine(static_cast<unsigned>(chrono::high_resolution_clock::now().time_since_epoch().count())));
			const int cols = 4, rows = 3;
			const float cardSize = 200, spacing = 40;
			float startX = (width - (cols * cardSize + (cols - 1) * spacing)) / 2.0f;
			float startY = (height - (rows * cardSize + (rows - 1) * spacing)) /
				2.0f;
			for (size_t i = 0; i < cards.size(); ++i) {
				cards[i].sprite.setPosition(startX + (i % cols) * (cardSize +
					spacing), startY + (i / cols) * (cardSize + spacing));
				cards[i].sprite.setScale(cardSize / cardBackTexture.getSize().x,
					cardSize / cardBackTexture.getSize().y);
			}
			needsReset = false;
		}
		Text backButton(L"← Назад", font, 36);
		backButton.setFillColor(Color(200, 200, 200));
		backButton.setOutlineColor(Color::Black);
		backButton.setOutlineThickness(2); backButton.setPosition(50, 30);
		bool hoveredBack =
			backButton.getGlobalBounds().contains((float)mousePos.x,
				(float)mousePos.y);
		if (hoveredBack && !wasHoveredBack) {
			hoverSound.play();
			wasHoveredBack = true;
		}
		else if (!hoveredBack) wasHoveredBack = false;
		backScale = smoothScale(backScale, hoveredBack ? 1.1f : 1.0f);
		backButton.setScale(backScale, backScale);
		if (hoveredBack) backButton.setFillColor(Color(0, 100, 0));
		window.draw(backButton);
		if (hoveredBack && mouseClicked) {
			needsReset = true; return true;
		}
		if (gameWon) {
			Text winText(L"Победа!", font, 60);
			winText.setFillColor(Color::Green);
			winText.setOutlineColor(Color::Black);
			winText.setOutlineThickness(3);
			winText.setOrigin(winText.getLocalBounds().width / 2,
				winText.getLocalBounds().height / 2); winText.setPosition(width / 2,
					height / 2 - 100);
			Text statsText(L"Вы нашли все пары за " +
				to_wstring(movesCount) + L" ходов.", font, 40);
			statsText.setFillColor(Color::White);
			statsText.setOutlineColor(Color::Black);
			statsText.setOutlineThickness(2);
			statsText.setOrigin(statsText.getLocalBounds().width / 2,
				statsText.getLocalBounds().height / 2); statsText.setPosition(width / 2,
					height / 2);
			window.draw(winText); window.draw(statsText);
			Text restartButton(L"Играть снова", font, 42);
			restartButton.setOrigin(restartButton.getLocalBounds().width / 2,
				restartButton.getLocalBounds().height / 2);
			restartButton.setPosition(width / 2, height / 2 + 100);
			bool hoveredRestart =
				restartButton.getGlobalBounds().contains((float)mousePos.x,
					(float)mousePos.y);
			if (hoveredRestart && !wasHoveredRestart) {
				hoverSound.play();
				wasHoveredRestart = true;
			}
			else if (!hoveredRestart) wasHoveredRestart = false;
			restartButton.setScale(smoothScale(restartButton.getScale().x,
				hoveredRestart ? 1.1f : 1.0f), smoothScale(restartButton.getScale().y,
					hoveredRestart ? 1.1f : 1.0f));
			restartButton.setFillColor(hoveredRestart ? Color(0, 100, 0) :
				Color::White); restartButton.setOutlineColor(Color::Black);
			restartButton.setOutlineThickness(2);
			window.draw(restartButton);
			if (hoveredRestart && mouseClicked) needsReset = true;
		}
		else {
			Text movesText(L"Ходы: " + to_wstring(movesCount), font, 30);
			movesText.setFillColor(Color(220, 220, 220));
			movesText.setPosition(width - movesText.getLocalBounds().width
				- 50, 30);
			window.draw(movesText);
			if (flippedCardIndices.size() == 2 &&
				flipClock.getElapsedTime().asSeconds() > 1.0f) {
				Card& card1 = cards[flippedCardIndices[0]]; Card& card2 =
					cards[flippedCardIndices[1]];
				if (card1.id == card2.id) {
					card1.isMatched = true; card2.isMatched = true;
					pairsFound++;
					if (pairsFound * 2 == cards.size()) gameWon = true;
				}
				else {
					card1.isFlipped = false; card2.isFlipped = false;
				}
				flippedCardIndices.clear();
			}
			for (size_t i = 0; i < cards.size(); ++i) {
				Card& card = cards[i];
				Texture* currentTexture = (card.isFlipped || card.isMatched) ?
					card.faceTexture : &cardBackTexture;
				card.sprite.setTexture(*currentTexture, true);
				card.sprite.setScale(200.0f / currentTexture->getSize().x, 200.0f
					/ currentTexture->getSize().y);
				window.draw(card.sprite);
				if (card.sprite.getGlobalBounds().contains((float)mousePos.x,
					(float)mousePos.y) && mouseClicked && !card.isFlipped &&
					!card.isMatched && flippedCardIndices.size() < 2) {
					card.isFlipped = true;
					flippedCardIndices.push_back(static_cast<int>(i));
					if (flippedCardIndices.size() == 2) {
						movesCount++;
						flipClock.restart();
					}
				}
			}
		}
		return false;
	}
	int main() {
		RenderWindow window(VideoMode::getDesktopMode(), L"",
			Style::Fullscreen);
		window.setVerticalSyncEnabled(true);
		Vector2u screenSize = window.getSize();
		float width = (float)screenSize.x;
		float height = (float)screenSize.y;
		Font globalFont;
		if (!globalFont.loadFromFile("DejaVuSans.ttf")) {
			cerr << "Ошибка	загрузки шрифта!" << endl; return 2; }
				AppState state = LOADING;
			Text loadingText(L"Загрузка", globalFont, 50);
			loadingText.setOrigin(loadingText.getLocalBounds().width / 2,
				loadingText.getLocalBounds().height / 2);
			loadingText.setPosition(width / 2, height / 2);
			loadingText.setFillColor(Color::White);
			Clock animationClock, totalDurationClock;
			int dotCount = 0;
			while (state == LOADING) {
				Event event;
				while (window.pollEvent(event)) {
					if (event.type == Event::Closed) window.close();
				}
				if (animationClock.getElapsedTime().asSeconds() > 0.4f) {
					dotCount = (dotCount + 1) % 4;
					animationClock.restart();
				}
				wstring dots;
				for (int i = 0; i < dotCount; ++i) {
					dots += L".";
				}
				loadingText.setString(L"Загрузка" + dots);
				window.clear(Color(20, 20, 20));
				window.draw(loadingText);
				window.display();
				if (totalDurationClock.getElapsedTime().asSeconds() > 2.0f) {
					state = MAIN_MENU;
				}
			}
			Menu menu({ L"История", L"Достопримечательности",
		   L"Культура", L"Известные люди", L"Тест", L"Игра", L"Справка",
		   L"Настройки", L"Выход" }, width, height);
			Sound hoverSound;
			hoverSound.setBuffer(menu.getBuffer());
			hoverSound.setVolume(100);
			Music backgroundMusic;
			bool musicEnabled = true;
			if (!backgroundMusic.openFromFile("Звуки/fonmus.ogg")) {
				cerr <<
					"Ошибка загрузки фоновой музыки!" << endl;
			}
			else {
				backgroundMusic.setLoop(true);
				backgroundMusic.setVolume(100); backgroundMusic.play();
			}
			float backButtonScale = 1.f;
			float scrollOffset = 0.f;
			const float scrollSpeed = 30.f;
			map<AppState, string> backgroundFiles = {
			{MAIN_MENU, "Изображения/фон_меню.jpg"}, {sec_istoria,
		   "Изображения/фон_история.jpg"},
			{sec_mesta, "Изображения/фон_места.jpg"}, {sec_kultura,
		   "Изображения/фон_культура.jpg"},
			{sec_ludi, "Изображения/фон_люди.jpg"}, {sec_test,
		   "Изображения/фон_тест.jpg"},
			{sec_igra, "Изображения/фон_игра.jpg"},
			{sec_nastroiki, "Изображения/фон_настройки.jpg"}
			};
			map<AppState, Texture> backgroundTextures;
			for (const auto& pair : backgroundFiles) {
				Texture tex;
				if (tex.loadFromFile(pair.second)) {
					backgroundTextures[pair.first]
						= tex;
				}
				else {
					cerr << "Ошибка загрузки фона: " << pair.second << endl;
				}
			}
			map<AppState, Sprite> backgroundSprites;
			for (auto& pair : backgroundTextures) {
				backgroundSprites[pair.first].setTexture(pair.second);
				backgroundSprites[pair.first].setScale(width /
					pair.second.getSize().x, height / pair.second.getSize().y);
			}
			vector<ContentItem> istoriaContent = {
			{L"Пинск впервые упоминается в летописях в 1097 году.", ""},
			{L"Это связано с хрониками Киевской Руси, где город отмечен как важный пункт.", ""},
			{L"Город находился на торговом пути, связывавшем Балтийское и Черное моря.", ""},
			{L"В составе Туровского княжества город играл роль регионального центра.", ""},
			{L"", "Изображения/туров.jpg"},
			{L"В XIV веке Пинск вошёл в состав Великого княжества Литовского, став столицей удельного княжества.", ""},
			{L"Город превратился в ключевой форпост на южных рубежах государства,", ""},
			{L" контролируя важные речные пути по Припяти и Ясельде.",
		   ""},
			{L"В этот период были основаны первые католические монастыри,такие как францисканский,", ""},
			{L"хотя доминирующей оставалась православная культура", ""
		   },
			{L"", "Изображения/вкл.jpg"},
			{L"После Люблинской унии ключевым событием для города стало получение Магдебургского права в 1581 году,", ""},
			{L"что дало пинчанам право на самоуправление и собственный суд.", ""},
			{L"Эта эпоха ознаменовалась расцветом каменного зодчества в стиле барокко,", ""},
			{L"символом которого стал монументальный иезуитский коллегиум,", ""},
			{L" превративший Пинск в важный образовательный центр.",
		   ""},
			{L"пинские ярмарки славились продажей сукна, соли и сельскохозяйственной продукции", ""},
			{L"Однако «золотой век» был прерван разрушительными войнами середины XVII века.", ""},
			{L"", "Изображения/рп.jpg"},
			{ L"Пинск вошёл в состав Российской империи в 1793 году после второго раздела Речи Посполитой.", "" },
			{L"Город стал уездным центром Минской губернии и находился под строгим административным контролем.", ""},
			{L"В течение XIX века здесь происходила активная русификация местного населения.", ""},
			{L"Пинск оказался в центре еврейского вопроса — до революции", ""},
			{L"здесь проживала одна из крупнейших еврейских общин.",
		   ""},
			{L"", "Изображения/россия.jpg"},
			{L"По окончанию Первой мировой войны и революции в России Пинск вошел в состав Польши", "" },
			{L"В 1939 году Пинск вошёл в состав СССР после присоединения Западной Беларуси.", ""},
			{L"В 1941 году город был оккупирован нацистами и сильно пострадал в годы Великой Отечественной войны.", ""},
			{L"Освобождён Красной армией в июле 1944 года.", ""},
			{L"До распада СССР город входил в состав Брестской области Белорусской ССР.", ""},
			{L"", "Изображения/ссср.jpg"},
			{ L"После 1991 года Пинск вошёл в состав независимой Беларуси.", "" },
			{L"Город сохранил своё значение как центр Полесья.", ""},
			{L"Здесь активно поддерживаются культурные традиции и региональные мероприятия.", ""},
			{L"Пинск остаётся важной частью белорусской истории и самобытности.", ""},
			{L"Сегодня он известен как спокойный, атмосферный город с богатым прошлым.", ""},
			{L"", "Изображения/нашидни.jpg"},
			};
			vector<ContentItem> mestaContent = {
			{L"Иезуитский коллегиум", ""},
			{L"Иезуитский коллегиум в Пинске был основан в конце XVI века.", ""},
			{L"Он стал одним из важнейших образовательных центров региона в эпоху Речи Посполитой.", ""},
			{L"Здание выдержано в стиле барокко и сохранилось до наших дней.", ""},
			{L"Сегодня в нём размещается музей Белорусского Полесья.",
		   ""},
			{L"", "Изображения/коллегиум.jpg"},
			{L"Улица Ленина", ""},
			{L"Улица Ленина — главная пешеходная улица Пинска, расположенная в историческом центре города.", ""},
			{L"Здесь сохранились здания XIX–начала XX века, придающие ей атмосферу старого города.", ""},
			{L"Улица популярна среди жителей и туристов как место для прогулок, отдыха и культурных мероприятий.", ""},
			{L"", "Изображения/ленка.jpg"},
			{L"Дворец Бутримовича", ""},
			{L"Дворец Бутримовича построен в конце XVIII века и считается одним из самых старых зданий Пинска.", ""},
			{L"Он сочетает элементы барокко и классицизма и долгое время использовался для разных нужд.", ""},
			{L"Сейчас в здании находится ЗАГС и музейная экспозиция.", ""},
			{L"", "Изображения/бутримович.jpg"},
			};
			vector<ContentItem> kulturaContent = {
			{L"Полесский драматический театр", ""},
			{L"Полесский драматический театр — один из культурных центров Пинска, основанный в 1939 году.", ""},
			{L"Здесь проходят спектакли по произведениям белорусских, русских и зарубежных авторов.", ""},
			{L"Театр активно участвует в фестивалях и творческих обменах с другими городами.", ""},
			{L"", "Изображения/драмтеатр.jpg"},
			{L"Фестиваль Юраўскі карагод", ""},
			{L"«Юраўскі карагод» — это ежегодный фольклорный фестиваль, проходящий на Полесье весной.", ""},
			{L"Он посвящён народным традициям Полесья и включает обряды, песни, танцы и ремесленные ярмарки.", ""},
			{L"Фестиваль собирает участников и зрителей со всей Беларуси и соседних стран.", ""},
			{L"", "Изображения/юрк.jpg"},
			{ L"Музей белорусского Полесья", "" },
			{L"Музей Белорусского Полесья — один из старейших музеев страны, основанный в 1926 году.", ""},
			{L"Он расположен в здании бывшего иезуитского коллегиума XVII века, которое является исторической ценностью.", ""},
			{L"В музее собрана богатая коллекция предметов, рассказывающих о природе, истории и культуре Полесья.", ""},
			{L"", "Изображения/музейп.jpg"},
			};
			vector<ContentItem> ludiContent = {
			{L"Якуб Колас", ""},
			{L"Якуб Колас — известный белорусский писатель и поэт, который жил и работал в Пинске в начале XX века.", ""},
			{L"Он часто упоминал город в своих произведениях и письмах, отражая жизнь местных жителей и природу Полесья.", ""},
			{L"Он внёс большой вклад в белорусскую литературу, вдохновляясь природой и историей Пинска и Полесья.", ""},
			{L"", "Изображения/колас.jpg"},
			{L"Наполеон Орда", ""},
			{L"Наполеон Орда — выдающийся художник и композитор, родившийся в Пинском районе в начале XIX века.", ""},
			{L"Он создал множество зарисовок архитектурных памятников Беларуси и соседних стран, сохранивших облик прошлого.", ""},
			{L"Работы Орды считаются важным историческим источником по культуре и архитектуре региона.", ""},
			{L"", "Изображения/орда.jpg"},
			{ L"Адам Нарушевич", "" },
			{L"Адам Нарушевич — белорусский поэт, историк и церковный деятель XVIII века, родившийся в Пинске.", ""},
			{L"Он автор одной из первых фундаментальных историй польского народа.", ""},
			{L"Нарушевич занимал важные посты в церкви и был членом Эдукационной комиссии Речи Посполитой.", ""},
			{L"", "Изображения/нарушевич.jpg"}
			};
			vector<Question> quizQuestions = {
			{ L"В каком году Пинск впервые упоминается в летописях?",
		   {L"987", L"1097", L"1241", L"1492"}, 1 }, { L"Что сегодня находится в здании Иезуитского коллегиума ? ", {L"Городская администрация",
		   L"Драматический театр", L"Музей Белорусского Полесья",
		   L"Университет"}, 2 }, { L"Какой известный белорусский писатель жил и работал в Пинске ? ", {L"Янка Купала", L"Максим Богданович", L"Василь Быков", L"Якуб Колас"}, 3 }, { L"«Юраўскі карагод» — это...", {L"Название главной площади", L"Ежегодный фольклорный фестиваль", L"Исторический документ", L"Местнаягазета"}, 1 }, { L"После второго раздела Речи Посполитой в 1793 году Пинск вошел в состав...", {L"Австрийской империи",
		   L"Пруссии", L"Российской империи", L"Остался независимым"}, 2}, { L"Какой художник и композитор родился в Пинском районе?",
		   {L"Иван Шишкин", L"Наполеон Орда", L"Казимир Малевич",L"Марк Шагал"}, 1 }
			};
			size_t currentQuestionIndex = 0; int score = 0;
			bool answerChosen = false; int chosenAnswerIndex = -1; bool
		   testFinished = false;
			map<string, Texture> contentImages;
			vector<string> imgPaths = {
			"Изображения/туров.jpg", "Изображения/вкл.jpg",
		   "Изображения/рп.jpg", "Изображения/россия.jpg",
		   "Изображения/ссср.jpg", "Изображения/нашидни.jpg",
			"Изображения/коллегиум.jpg", "Изображения/ленка.jpg",
		   "Изображения/бутримович.jpg", "Изображения/драмтеатр.jpg",
			"Изображения/юрк.jpg", "Изображения/музейп.jpg",
		   "Изображения/колас.jpg", "Изображения/орда.jpg",
		   "Изображения/нарушевич.jpg"
			};
			for (const string& path : imgPaths) {
			Texture tex;
			if (tex.loadFromFile(path)) { contentImages[path] = tex; }
			else {
			cerr << "Ошибка загрузки изображения: " << path << endl;
   }
	}
	Texture cardBackTexture;
	if (!cardBackTexture.loadFromFile("Изображения/card_back.jpg"))
   {
	cerr << "Ошибка загрузки рубашки карты!" << endl;
  }
vector<string> cardImagePaths = {
"Изображения/коллегиум.jpg",
"Изображения/бутримович.jpg", "Изображения/колас.jpg",
"Изображения/орда.jpg", "Изображения/драмтеатр.jpg",
"Изображения/юрк.jpg"
 };
 map<string, Texture> cardFaceTextures;
 for (const auto& path : cardImagePaths) {
 Texture tex;
 if (tex.loadFromFile(path)) { cardFaceTextures[path] = tex; }
 else {
 cerr << "Ошибка загрузки текстуры для карты: " << path
<< endl;
 }
}
vector<Card> gameCards; int movesCount = 0; int pairsFound = 0;
bool gameWon = false; vector<int> flippedCardIndices; Clock
flipClock;
 bool running = true;
 while (running) {
 Event event;
 Vector2i mousePos = Mouse::getPosition(window);
 bool mouseClicked = false;
 while (window.pollEvent(event)) {
 if (event.type == Event::Closed) running = false;
 if (event.type == Event::MouseButtonPressed &&
event.mouseButton.button == Mouse::Left) {
 mouseClicked = true;
 }
 if (event.type == Event::MouseWheelScrolled) {
 if (state != MAIN_MENU && state != sec_nastroiki && state
!= sec_test && state != sec_igra) {
 scrollOffset -= event.mouseWheelScroll.delta *
scrollSpeed;
 if (scrollOffset < 0) scrollOffset = 0;
 }
 }
 }
 window.clear();
 switch (state) {
 case LOADING:
 break;
 case MAIN_MENU:
 if (backgroundSprites.count(state)) {
window.draw(backgroundSprites[state]);
 }
scrollOffset = 0; backButtonScale = 1.f;
menu.draw(window, mousePos, mouseClicked, state, window);
break;
case sec_istoria:
if (backgroundSprites.count(state)) {
window.draw(backgroundSprites[state]);
 }
if (drawSection(window, L"История", globalFont, mousePos,
mouseClicked, width, backButtonScale, hoverSound, scrollOffset,
istoriaContent, contentImages)) state = MAIN_MENU;
 break;
 case sec_mesta:
 if (backgroundSprites.count(state)) {
window.draw(backgroundSprites[state]);
 }
if (drawSection(window, L"Достопримечательности",
globalFont, mousePos, mouseClicked, width, backButtonScale,
hoverSound, scrollOffset, mestaContent, contentImages)) state =
MAIN_MENU;
 break;
 case sec_kultura:
 if (backgroundSprites.count(state)) {
window.draw(backgroundSprites[state]);
 }
if (drawSection(window, L"Культура", globalFont, mousePos,
mouseClicked, width, backButtonScale, hoverSound, scrollOffset,
kulturaContent, contentImages)) state = MAIN_MENU;
 break;
 case sec_ludi:
 if (backgroundSprites.count(state)) {
window.draw(backgroundSprites[state]);
 }
if (drawSection(window, L"Известные люди", globalFont,
mousePos, mouseClicked, width, backButtonScale, hoverSound,
scrollOffset, ludiContent, contentImages)) state = MAIN_MENU;
 break;
 case sec_test:
 if (backgroundSprites.count(state)) {
window.draw(backgroundSprites[state]);
 }
scrollOffset = 0;
if (drawTest(window, globalFont, mousePos, mouseClicked,
width, backButtonScale, hoverSound, quizQuestions,
currentQuestionIndex, score, answerChosen, chosenAnswerIndex,
testFinished)) state = MAIN_MENU;
 break;
 case sec_igra:
 if (backgroundSprites.count(state)) {
window.draw(backgroundSprites[state]);
 }
scrollOffset = 0;
if (drawGame(window, globalFont, mousePos, mouseClicked,
width, height, backButtonScale, hoverSound, gameCards,
cardFaceTextures, cardBackTexture, movesCount, pairsFound,
gameWon, flippedCardIndices, flipClock)) state = MAIN_MENU;
 break;
 case sec_nastroiki:
 if (backgroundSprites.count(state)) {
window.draw(backgroundSprites[state]);
 }
scrollOffset = 0;
if (drawSettings(window, globalFont, mousePos, mouseClicked,
width, backButtonScale, hoverSound, musicEnabled,
backgroundMusic)) state = MAIN_MENU;
 break;
 }
 window.display();
 }
 return 0;
}