using UnityEngine;
using UnityEngine.InputSystem;

namespace CloudWings
{
    [RequireComponent(typeof(FlightDisplay))]
    public sealed class FlightCourse : MonoBehaviour
    {
        public Transform aircraft, propeller, axes;
        public Camera chase;
        public Transform[] gates;
        public Material currentGate, waitingGate, clearedGate;
        public const float Radius = 6.2f;
        public enum Phase { Ready, Flying, Paused, Missed, Finished }
        public Phase State { get; private set; }
        public FlightMotor Plane { get; private set; }
        public bool Automatic { get; private set; }
        public float Elapsed { get; private set; }
        public int Passed { get; private set; }
        public float LastGate { get; private set; }
        public bool SideView { get; private set; }
        public bool ShowHud { get; private set; } = true;
        public bool InValley => scenery != null && scenery.Visible;
        ValleyEnvironment scenery;
        public Vector3 Target => gates[Mathf.Min(Passed, gates.Length - 1)].position;
        float spinner;
        Vector3 followVelocity;

        void Awake()
        {
            Application.targetFrameRate = 90;
            scenery = new ValleyEnvironment(this);
            ResetRun();
        }

        public void ToggleScenery() => scenery.Toggle();

        void OnDestroy() => scenery?.Release();

        public void ResetRun()
        {
            State = Phase.Ready;
            Plane = new FlightMotor();
            Automatic = SideView = false;
            Elapsed = Passed = 0;
            LastGate = -10;
            axes.gameObject.SetActive(false);
            followVelocity = Vector3.zero;
            foreach (var trail in aircraft.GetComponentsInChildren<TrailRenderer>()) trail.Clear();
            RefreshGates();
            Pose(0, true);
            foreach (var trail in aircraft.GetComponentsInChildren<TrailRenderer>()) trail.Clear();
        }

        void RefreshGates()
        {
            for (int i = 0; i < gates.Length; i++)
                gates[i].GetComponent<MeshRenderer>().sharedMaterial =
                    i < Passed ? clearedGate : (i == Passed ? currentGate : waitingGate);
        }

        public void ToggleFlight()
        {
            if (State == Phase.Missed || State == Phase.Finished) ResetRun();
            State = State == Phase.Flying ? Phase.Paused : Phase.Flying;
        }

        public void ToggleDemo()
        {
            if (State == Phase.Missed || State == Phase.Finished) ResetRun();
            Automatic = !Automatic;
            State = Phase.Flying;
        }

        public void ToggleView()
        {
            SideView = !SideView;
            followVelocity = Vector3.zero;
            Pose(0, true);
        }

        void Update()
        {
            var k = Keyboard.current;
            Vector2 stick = default;
            bool boost = false;
            if (k != null)
            {
                if (k.rKey.wasPressedThisFrame) { ResetRun(); return; }
                if (k.spaceKey.wasPressedThisFrame) ToggleFlight();
                if (k.fKey.wasPressedThisFrame) ToggleDemo();
                if (k.vKey.wasPressedThisFrame) axes.gameObject.SetActive(!axes.gameObject.activeSelf);
                if (k.hKey.wasPressedThisFrame) ShowHud = !ShowHud;
                if (k.cKey.wasPressedThisFrame) ToggleView();
                if (k.mKey.wasPressedThisFrame) ToggleScenery();
                if (k.escapeKey.wasPressedThisFrame)
                {
                    if (State == Phase.Flying) State = Phase.Paused;
                    else ShowHud = true;
                }
                stick.x = ((k.dKey.isPressed || k.rightArrowKey.isPressed) ? 1 : 0)
                        - ((k.aKey.isPressed || k.leftArrowKey.isPressed) ? 1 : 0);
                stick.y = ((k.wKey.isPressed || k.upArrowKey.isPressed) ? 1 : 0)
                        - ((k.sKey.isPressed || k.downArrowKey.isPressed) ? 1 : 0);
                boost = k.leftShiftKey.isPressed || k.rightShiftKey.isPressed;
                if (stick != Vector2.zero)
                {
                    Automatic = false;
                    if (State == Phase.Ready) State = Phase.Flying;
                }
            }
            float dt = Mathf.Min(Time.deltaTime, 0.08f);
            if (State == Phase.Flying)
            {
                for (float left = dt; left > 0 && State == Phase.Flying;)
                {
                    float step = Mathf.Min(1f / 120, left);
                    Advance(step, stick, boost);
                    left -= step;
                }
                Pose(dt, false);
            }
            if (State == Phase.Ready || State == Phase.Flying)
            {
                spinner = (spinner + dt * (State == Phase.Ready ? 360 : Plane.Speed * 95)) % 360;
                propeller.localRotation = Quaternion.AngleAxis(spinner, Vector3.forward);
            }
        }

        void Advance(float step, Vector2 stick, bool boost)
        {
            Vector3 old = Plane.Position;
            if (Automatic) stick = Plane.Follow(Target);
            Plane.Step(step, stick, boost);
            Elapsed += step;
            if (Plane.Position.y < 1.5f || Plane.Position.y > 28 || Mathf.Abs(Plane.Position.x) > 60)
            {
                State = Phase.Missed;
                return;
            }
            if (!FlightMotor.Crossed(old, Plane.Position, Target, Radius, out bool inside)) return;
            if (!inside) { State = Phase.Missed; return; }
            LastGate = Elapsed;
            Passed++;
            RefreshGates();
            if (Passed == gates.Length) State = Phase.Finished;
        }

        // 镜头的位置跟随航向，滚转只跟随机翼倾角的一小部分。
        public void Pose(float dt, bool snap)
        {
            aircraft.SetPositionAndRotation(Plane.Position, Plane.Attitude);
            Quaternion heading = Quaternion.Euler(0, Plane.Heading, 0);
            Vector3 offset = SideView ? new Vector3(8.2f,3.6f,-7.4f) : new Vector3(0,3.3f,-11);
            Transform eye = chase.transform;
            Vector3 wanted = Plane.Position + heading * offset;
            eye.position = snap ? wanted : Vector3.SmoothDamp(eye.position, wanted, ref followVelocity, 0.115f, Mathf.Infinity, dt);
            Vector3 focus = SideView ? Plane.Position + Vector3.up * 0.75f
                : Plane.Position + Plane.Course * (Vector3.forward * 8) + Vector3.up * 1.42f;
            Quaternion direction = Quaternion.LookRotation(focus - eye.position,Vector3.up);
            eye.rotation = direction * Quaternion.AngleAxis(-Plane.Roll * 0.13f,Vector3.forward);
            float fov = Mathf.Lerp(53, 61, Mathf.InverseLerp(FlightMotor.Cruise,25,Plane.Speed));
            chase.fieldOfView = snap ? fov : Mathf.Lerp(chase.fieldOfView, fov, 1 - Mathf.Exp(-5*dt));
        }
    }
}
