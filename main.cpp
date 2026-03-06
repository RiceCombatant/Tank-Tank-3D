#include "DxLib.h"
#include <cmath>
#include <vector>
#include <string>
#include <cstdlib>

struct Missile3D {
    float x, y, z;
    float dx, dz;
    bool isAlive;
};

struct Enemy3D{
    VECTOR minPos; // 左下前の座標
    VECTOR maxPos; // 右上奥の座標
    bool isAlive;
};

// コンソール版の main() の代わりになる、Windowsアプリ用のメイン関数です
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow)
{
    ChangeWindowMode(TRUE);// ウィンドウモード
    SetMainWindowText("Tank Tank 3D - Let's go 3D space");// ウィンドウのタイトルを変更
    if (DxLib_Init() == -1) return -1;// ＤＸライブラリの初期化
    // 描画先を「裏画面」にする
    SetDrawScreen(DX_SCREEN_BACK);
    SetUseZBuffer3D(TRUE);
    SetWriteZBuffer3D(TRUE);
    SetLightAmbColor(GetColorF(0.5f, 0.5f, 0.5f, 1.0f)); //空間全体を照らす光
    MATERIALPARAM Mat;
    Mat.Diffuse = GetColorF(1.0f, 1.0f, 1.0f, 1.0f); // 太陽の光をどれくらい反射するか
    Mat.Ambient = GetColorF(1.0f, 1.0f, 1.0f, 1.0f); // 環境光をどれくらい反射するか
    Mat.Specular = GetColorF(0.0f, 0.0f, 0.0f, 0.0f); // キラキラしたツヤ
    Mat.Emissive = GetColorF(0.0f, 0.0f, 0.0f, 0.0f); // 自ら光るか
    Mat.Power    = 0.0f;

    SetMaterialParam(Mat); // 設定した材質を適用する

    struct Wall3D {
        VECTOR minPos;
        VECTOR maxPos;
    };
    std::vector<Wall3D> walls;
    std::vector<Enemy3D> enemies;
    std::vector<std::string> field = {
        "##########",
        "#        #",
        "#   E    #",
        "#        #",
        "#        #",
        "#        #",
        "#        #",
        "#        #",
        "#        #",
        "##########"
    };
    
    float blockSize = 40.0f; // 1ブロックの大きさ
    
    // 設計図を読み込んで、壁と敵を3D空間に配置する
    for (int y = 0; y < field.size(); ++y) {
        for (int x = 0; x < field[y].size(); ++x) {

            // ブロックの基準となる座標を計算
            float worldX = x * blockSize;
            float worldZ = y * blockSize;

            if (field[y][x] == '#') {
                // 壁を作る
                Wall3D w;
                w.minPos = VGet(worldX, 0.0f, worldZ);
                w.maxPos = VGet(worldX + blockSize, blockSize, worldZ + blockSize);
                walls.push_back(w);
            }
            else if (field[y][x] == 'E') {
                // ここに敵を配置する
                Enemy3D e;
                // 敵は少し小さめ(幅20, 高さ30)にする
                e.minPos = VGet(worldX + 10.0f, 0.0f, worldZ + 10.0f);
                e.maxPos = VGet(worldX + 30.0, 30.0f, worldZ + 30.0f);
                e.isAlive = true;
                enemies.push_back(e);
            }
        }
    }

    // プレイヤー（カメラ）状態
    float playerX = 90.0f;
    float playerY = 20.0f;
    float playerZ = 90.0f;
    // 向いている角度、DxLibではラジアンという単位
    float angle = DX_PI_F / 2.0f;
    // 移動スピードと回転スピード
    float speed = 2.0f;
    float turnSpeed = 0.05f;

    std::vector<Missile3D> missiles;
    std::vector<Missile3D> enemyMissiles;

    // ProcessMessage() はWindowsを正常に動かすため
    // ClearDrawScreen() は毎フレーム画面を真っ黒にリセットする処理
    while (ProcessMessage() == 0 && ClearDrawScreen() == 0)
    {
        // 1.首を振る（左右キーで視点を回転）
        if (CheckHitKey(KEY_INPUT_LEFT) == 1)  angle += turnSpeed; // 左を向く
        if (CheckHitKey(KEY_INPUT_RIGHT) == 1) angle -= turnSpeed; // 右を向く

        // 2.向いている方向（ベクトル）を計算

        // 正面の方向
        float dirX = cos(angle);
        float dirZ = sin(angle);
        
        // 右かに歩き用の方向（正面から90度＝PI/2 足した角度）
        float rightX = cos(angle + DX_PI_F / 2.0f);
        float rightZ = sin(angle + DX_PI_F / 2.0f);

        // 3.歩く
        // どれくらい移動したいかを計算する
        float moveX = 0.0f;
        float moveZ = 0.0f;

        if (CheckHitKey(KEY_INPUT_W) == 1) { moveX += dirX * speed; moveZ += dirZ * speed; } // 前へ
        if (CheckHitKey(KEY_INPUT_S) == 1) { moveX -= dirX * speed; moveZ -= dirZ * speed; } // 後ろへ
        if (CheckHitKey(KEY_INPUT_A) == 1) { moveX += rightX * speed; moveZ += rightZ * speed; } // 左かに歩き
        if (CheckHitKey(KEY_INPUT_D) == 1) { moveX -= rightX * speed; moveZ -= rightZ * speed; } // 右かに歩き

        // プレイヤーの体の大きさ（半径）
        float playerSize = 5.0f;

        float nextX = playerX + moveX;
        bool hitX = false;
        for (const auto& wall : walls) {
            // 移動先のX座標が、壁の中に入ってしまうか？
            if (nextX + playerSize > wall.minPos.x && nextX - playerSize < wall.maxPos.x &&
                playerY > wall.minPos.y && playerY < wall.maxPos.y &&
                playerZ + playerSize > wall.minPos.z && playerZ - playerSize < wall.maxPos.z)
            {
                hitX = true; // 壁にぶつかった
                break;
            }
        }
        // ぶつからなければ、実際にＸ座標を移動させる
        if (!hitX) {
            playerX = nextX;
        }

        // ===Z方向のあたり判定===
        float nextZ = playerZ + moveZ;
        bool hitZ = false;
        for (const auto& wall : walls) {
            // 移動先のZ座標が、壁の中に入ってしまうか？
            if (playerX + playerSize > wall.minPos.x && playerX - playerSize < wall.maxPos.x &&
                playerY > wall. minPos.y && playerY < wall.maxPos.y &&
                nextZ + playerSize > wall.minPos.z && nextZ - playerSize < wall.maxPos.z)
            {
                hitZ = true; //壁にぶつかった
                break;
            }
        }
        // ぶつからなければ、実際にZ座標を移動させる
        if (!hitZ) {
            playerZ = nextZ;
        }

        if (CheckHitKey(KEY_INPUT_Q) == 1) break; // Qキーで終了

        if (CheckHitKey(KEY_INPUT_SPACE) == 1) {
            float missileSpeed = 5.0f; // ミサイルの飛ぶスピード

            // 今向いている方向（dirX, dirZ）にスピードをかけたものをセット
            missiles.push_back({
                playerX, playerY, playerZ, // 発射位置（今のプレイヤーの位置）
                dirX * missileSpeed,       // Ｘ方向の勢い
                dirZ * missileSpeed,       // Ｚ方向の勢い
                true
            });
        }

            // 敵の移動AI（プレイヤーを追いかける）
    float enemySpeed = 0.5f; // プレイヤーより少し遅い

    for (auto& enemy : enemies) {
        if (!enemy.isAlive) continue; // 死んでいる敵は動かない

        // 敵の中心座標を計算
        float enemyCX = (enemy.minPos.x + enemy.maxPos.x) / 2.0f;
        float enemyCZ = (enemy.minPos.z + enemy.maxPos.z) / 2.0f;

        // プレイヤーへの方向（ベクトル）を計算
        float vecX = playerX - enemyCX;
        float vecZ = playerZ - enemyCZ;

        // 直線距離を求める（三平方の定理：sqrt はルートの計算
        float distance = sqrt(vecX * vecX + vecZ * vecZ);

        // プレイヤーにピッタリ重ならないよう、少し距離を開けて追跡
        if (distance > 15.0f) {
            // 方向を正規化（長さを1にする）してスピードをかける
            float eMoveX = (vecX / distance) * enemySpeed;
            float eMoveZ = (vecZ / distance) * enemySpeed;

            // 敵の座標を更新（箱のminとmaxを両方ともずらす
            enemy.minPos.x += eMoveX;
            enemy.maxPos.x += eMoveX;
            enemy.minPos.z += eMoveZ;
            enemy.maxPos.z += eMoveZ;

            if (rand() % 100 == 0) {
                float eMissileSpeed = 3.0f; // プレイヤーの弾より遅め

                Missile3D em;
                em.x = enemyCX; // 敵の中心から発射
                em.y = 20.0f;   // 敵の胸の高さくらい
                em.z = enemyCZ;
                // プレイヤーへ向かうベクトル（長さ1）にスピードをかける
                em.dx = (vecX / distance) * eMissileSpeed;
                em.dz = (vecZ / distance) * eMissileSpeed;
                em.isAlive = true;

                enemyMissiles.push_back(em);
            }
        }
        else {
            // 距離が15.0f以下になった＝プレイヤーにかみついた。
            // コンソール晩であったゲームオーバーのフラグを立てる場所
            SetMainWindowText("Tank Tank 3D - GAME OVER");
        }
    }

        // 4.カメラのセットと描画
        VECTOR cameraPos = VGet(playerX, playerY, playerZ);

        // 注視点 ＝ 今いる場所から、向いている方向（dirX, dirZ）へ少し伸ばした先
        VECTOR cameraTarget = VGet(playerX + dirX * 10.0f, playerY, playerZ + dirZ * 10.0f);

        SetCameraPositionAndTarget_UpVecY(cameraPos, cameraTarget);

        //地面と緑の箱を描画
        DrawLine3D(VGet(-200.0f, 0.0f, 0.0f), VGet(200.0f, 0.0f, 0.0f), GetColor(255, 0, 0));
        DrawLine3D(VGet(0.0f, 0.0f, -200.0f), VGet(0.0f, 0.0f, 200.0f), GetColor(255, 0, 0));
        for (const auto& enemy : enemies) {
            if (enemy.isAlive) {
                DrawCube3D(enemy.minPos, enemy.maxPos, GetColor(255, 255, 255), GetColor(0, 255, 0), TRUE);
            }
        }

            for (const auto& wall : walls) {
                // 壁はグレー
                DrawCube3D(wall.minPos, wall.maxPos, GetColor(255, 255,255),GetColor(100, 100, 100), TRUE);
            }

        auto it = missiles.begin();
        while (it != missiles.end()) {
            // 座標を更新
            it->x += it->dx;
            it->z += it->dz;

            // 1．ミサイルを描画
            // DrawSphere3D(中心座標, 半径, 分割数, 色, 塗りつぶし, 線無し)
            DrawSphere3D(VGet(it->x, it->y, it->z), 3.0f, 8, GetColor(255, 255 , 0), GetColor(255, 255, 0), TRUE);

            bool isHit = false;

            // 2．敵とのあたり判定
            for (auto& enemy : enemies) {
                if (!enemy.isAlive) continue; // 死んでいる敵は無視

                // ミサイルの座標(x,y,z)が敵の箱(min~max)の中に入っているか?
                if (it->x > enemy.minPos.x && it->x < enemy.maxPos.x &&
                    it->y > enemy.minPos.y && it->y < enemy.maxPos.y &&
                    it->z > enemy.minPos.z && it->z < enemy.maxPos.z)
                {
                    // Hit
                    enemy.isAlive = false;
                    isHit = true;
                    break;
                }
            }

            // 3．処理の分岐
            if (isHit) {
                // 敵に当たったらミサイル消滅
                it = missiles.erase(it);
            }
            else if (it->x > 500.0f || it->x < -500.0f || it->z > 500.0f || it->z < -500.0f) {
                // 遠くに行きすぎたら消す
                it = missiles.erase(it);
            } else {
                ++it;
            }
        }

        // 敵のミサイルの移動とあたり判定（対プレイヤー）
        auto e_it = enemyMissiles.begin();
        while (e_it != enemyMissiles.end()) {
            e_it->x += e_it->dx;
            e_it->z += e_it->dz;

            // 敵の弾は赤色で描画
            DrawSphere3D(VGet(e_it->x, e_it->y, e_it->z), 3.0f, 8, GetColor(255, 0, 0), GetColor(255, 0, 0), TRUE);

            // プレイヤーとのあたり判定（距離で測る）
            // ミサイルとプレイヤーのX・Zの距離を測る
            float pxVec = playerX - e_it->x;
            float pzVec = playerZ - e_it->z;
            float pDist = sqrt(pxVec * pxVec + pzVec * pzVec);

            // プレイヤーの体の大きさ（半径5.0f）より近づいたらヒット
            if (pDist < 5.0f) {
                // 当たった・とりあえずウィンドウタイトルでゲームオーバーを知らせる
                SetMainWindowText("Tank Tank 3D - GAME OVER (HIT BY MISSILE)");
                e_it = enemyMissiles.erase(e_it);
            }
            else if (e_it->x > 500.0f || e_it->x < -500.0f || e_it->z > 500.0f || e_it->z < -500.0f) {
                // 遠くに行きすぎたら消す
                e_it = enemyMissiles.erase(e_it);
            } else {
                ++e_it;
            }
        }

        // 裏画面に描いたものを、表の画面に反映
        ScreenFlip();
    }
    // ＤＸライブラリの使用終了処理
    DxLib_End();

    return 0;
}