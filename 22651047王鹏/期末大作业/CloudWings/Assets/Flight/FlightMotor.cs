using UnityEngine;

namespace CloudWings
{
    // 教学用运动学模型。偏航改变航线，滚转控制机翼倾角。
    public sealed class FlightMotor
    {
        public const float BankLimit = 24f;
        public const float Cruise = 16f;
        public const float BankDuration = 0.70f;
        public Vector3 Position { get; private set; } = new Vector3(0, 9, 0);
        public float Heading { get; private set; }
        public float Elevation { get; private set; }
        public float Speed { get; private set; } = Cruise;
        public float Roll => -Mathf.DeltaAngle(0f, bank.eulerAngles.z);
        public Quaternion Course => Quaternion.Euler(-Elevation, Heading, 0f);
        public Quaternion Attitude => Course * bank;
        Quaternion bank = Quaternion.identity;
        Quaternion from, to;
        float bankTime = 1f;
        float bankGoal;

        public void Step(float dt, Vector2 stick, bool boost)
        {
            stick.x = Mathf.Clamp(stick.x, -1, 1);
            stick.y = Mathf.Clamp(stick.y, -1, 1);
            Speed = Mathf.MoveTowards(Speed, boost ? 25f : Cruise, 12f * dt);
            Heading = Mathf.Clamp(Heading + 30f * dt * stick.x, -48, 48);
            Elevation = Mathf.MoveTowards(Elevation, stick.y * 16f, dt * 42f);

            // 松键后只将局部滚转归零。起点锁定在松键那一帧，进度过半时角度也减半。
            float target = BankLimit * stick.x;
            if (Mathf.Abs(target - bankGoal) > 0.01f)
            {
                bankGoal = target;
                from = bank;
                to = Quaternion.AngleAxis(-target, Vector3.forward);
                bankTime = 0;
            }
            if (bankTime < 1)
            {
                bankTime = Mathf.Min(1, bankTime + dt / BankDuration);
                bank = Quaternion.Slerp(from, to, bankTime);
            }
            // 局部 +Z 转到世界坐标，沿机头方向积分。机翼滚转不改变前向量。
            Position += Attitude * Vector3.forward * (Speed * dt);
        }

        // 自动演示与手动飞行共用 Step，不直接修改飞机的位置。
        public Vector2 Follow(Vector3 target)
        {
            Vector3 delta = target - Position;
            float yaw = Mathf.Atan2(delta.x, Mathf.Max(2, delta.z)) * Mathf.Rad2Deg;
            float error = Mathf.DeltaAngle(Heading, yaw);
            float climb = Mathf.Atan2(delta.y, Mathf.Max(3, delta.z)) * Mathf.Rad2Deg;
            float turn = Mathf.Abs(error) < 0.7f ? 0 : Mathf.Sign(error);
            return new Vector2(turn, Mathf.Clamp(climb / 16f, -1, 1));
        }

        // 取前后两帧连线与光环平面的交点，避免加速时跳过判定。
        // 本航线的光环全部平行于 XY 平面，以机身参考点为判定点。
        public static bool Crossed(Vector3 a, Vector3 b, Vector3 center, float radius, out bool hit)
        {
            hit = false;
            if (a.z >= center.z || b.z < center.z) return false;
            float t = (center.z - a.z) / (b.z - a.z);
            hit = (Vector3.Lerp(a, b, t) - center).sqrMagnitude <= radius * radius;
            return true;
        }
    }
}
