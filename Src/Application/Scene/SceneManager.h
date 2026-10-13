#pragma once

class BaseScene;
class Transition;

class SceneManager
{
public :

	// シーン情報
	enum class SceneType
	{
		Game,
	};

	//enumをハッシュ化
	struct EnumHush {
		template <typename T>
		size_t operator()(T t) const {
			return static_cast<size_t>(t);
		}
	};

	// マネージャーの初期化
	void Init();

	void PreUpdate();
	void Update();
	void PostUpdate();

	void PreDraw();
	void Draw();
	void DrawSprite();
	void DrawDebug();

	// 引数 toMenu: true ならリトライ後にメニュー状態へ戻る
	void RetryGameScene(bool toMenu = false);

	// 現在のシーンを明示的に解放する
	void Release()
	{
		m_currentScene = nullptr;
	}

	// 次のシーンをセット (次のフレームから切り替わる)
	void SetNextScene(SceneType _nextScene)
	{
		m_nextSceneType = _nextScene;
	}

	void Start();

	// 現在のシーンのオブジェクトリストを取得
	const std::list<std::shared_ptr<KdGameObject>>& GetObjList();

	// 現在のシーンにオブジェクトを追加
	void AddObject(const std::shared_ptr<KdGameObject>& _obj);

	// 当たり判定を種類別リストを取得
	const std::vector<std::shared_ptr<KdGameObject>>& GetGroundObjList();
	const std::vector<std::shared_ptr<KdGameObject>>& GetBumpObjList();
	const std::vector<std::shared_ptr<KdGameObject>>& GetDamageObjList();
	void GetNearbyBumpObjList(const Math::Vector3& pos, std::vector<std::weak_ptr<KdGameObject>>& outList);

private :

	// 現在のシーンのインスタンスを保持しているポインタ
	std::unordered_map<SceneType, std::shared_ptr<BaseScene>, EnumHush> m_sceneMap;

	// 現在のシーンのインスタンスを保持しているポインタ
	std::shared_ptr<BaseScene> m_currentScene = nullptr;

	// 現在のシーンの種類を保持している変数
	SceneType m_currentSceneType = SceneType::Game;
	bool m_isRetryToMenu = false;
	
	// 次のシーンの種類を保持している変数
	SceneType m_nextSceneType = m_currentSceneType;

	// トランジション変数
	std::shared_ptr<Transition> m_spTransition = nullptr;

	// リトライ待機中かどうか
	bool m_isRetryPending = false;

private:

	SceneManager() {}
	~SceneManager() {}

public:

	// シングルトンパターン
	// 常に存在する && 必ず1つしか存在しない(1つしか存在出来ない)
	// どこからでもアクセスが可能で便利だが
	// 何でもかんでもシングルトンという思考はNG
	static SceneManager& Instance()
	{
		static SceneManager instance;
		return instance;
	}
};
