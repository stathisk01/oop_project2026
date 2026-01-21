#include <iostream>
#include <vector>
#include <memory>
#include <string>
#include <cstdlib>
#include <thread>
#include <chrono>
#include <unordered_map>
#include <algorithm>

using namespace std;

struct Position{
   int x;
   int y;
};

enum class ObjectType {
    SelfDrivingCar,
    ParkedCar,
    MovingCar,
    Bike,
    StopSign,
    TrafficLight
};

string colorize(char glyph, ObjectType type) {
    string color;

    switch(type) {
        case ObjectType::TrafficLight:
            if (glyph == 'R') color = "\033[31m";
            else if (glyph == 'G') color = "\033[32m";
            else if (glyph == 'Y') color = "\033[33m";
            else color = "\033[37m";
            break;

        case ObjectType::ParkedCar:  color = "\033[34m"; break;
        case ObjectType::StopSign:   color = "\033[31m"; break;
        case ObjectType::Bike:       color = "\033[36m"; break;
        case ObjectType::MovingCar:  color = "\033[35m"; break;
        case ObjectType::SelfDrivingCar: color = "\033[33m"; break;
        
        default:                     color = "\033[0m";  break;
    }

    return color + string(1, glyph) + "\033[0m";
}

enum class Direction { Up, Down, Left, Right};

class WorldObject {
    protected:
        Position pos;
        char glyph;
        ObjectType type;
        string id;
        string SensorInfo;
    public:
        WorldObject(Position p, char g, ObjectType t, string i) : pos(p), glyph(g), type(t), id(i) {
        }
        virtual ~WorldObject() = default;
        
        Position getPosition () const {return pos; } 
        char getGlyph () const {return glyph;}
        ObjectType getType () const {return type;}
        string getID () const {return id; }

        virtual void update(int tick, int worldW, int WorldH, const vector<unique_ptr<WorldObject>>& objects) {}
        
        virtual bool isAlive() const { return true; }

        virtual string getSensorInfo() const { return SensorInfo; }

        virtual bool isMoving() const { return false; }
        virtual int getSpeed() const { return 0; }
        virtual Direction getDirection() const { return Direction::Right; }
};

class GridWorld {
    private:
        int width;
        int height;
        vector<unique_ptr<WorldObject>> objects;

    public:
        GridWorld(int w, int h) : width(w), height(h) {}

        void draw() const {
            
            cout << "\033[H";
            
            cout << "+ ";
            
            for (int x = 0; x < (width); x++) {
                cout << "- ";
            }
                cout << "+" << endl;
                    for (int y = 0; y < height; y++) {
                        cout<<"| ";
                        for (int x = 0; x < width; x++) {



                            bool printed = false;

                            for (const unique_ptr<WorldObject>& obj : objects) {
                                Position p = obj->getPosition();

                                if (p.x == x && p.y == y) {
                                    cout << colorize(obj->getGlyph(), obj->getType()) << " ";
                                    printed = true;
                                    break;
                                }
                            }

                            if (!printed) {
                                cout << ". ";
                            }
                        }
                cout << "|" << endl;
            }
            cout << "+ ";
            for (int x = 0; x < width; x++) {
                cout << "- ";
            }

            cout << "+" << endl;
    }

        void update(int tick) {
            for (auto& obj : objects) {
                obj->update(tick, width, height, objects);
            }

            for (auto it=objects.begin(); it!=objects.end();) {
                if(!(*it)->isAlive()) {
                    it=objects.erase(it);
                }
                else {
                    ++it;
                }
            }
        }


    void addObject(unique_ptr<WorldObject> obj) {
        objects.push_back(move(obj));
    }

    
};

class StaticObject : public WorldObject {
    public:
        StaticObject(Position p, char g, ObjectType t, string i) : WorldObject(p, g, t, i) {}
};

class MovingObject : public WorldObject {
    private:
        Direction dir;
        int speed;
        bool alive = true;

    public:
        MovingObject(Position p, char g, ObjectType t, string i, Direction d, int s)
        : WorldObject(p,g,t,i), dir(d), speed(s) {}

        void update(int tick, int worldW, int worldH, const vector<unique_ptr<WorldObject>>& objects) override {
            for(int i=0; i<speed; i++) {
                if (dir==Direction::Right) pos.x+=1;
                else if (dir==Direction::Left) pos.x-=1;
                else if (dir==Direction::Up) pos.y-=1;
                else if (dir==Direction::Down) pos.y+=1;

                if(pos.x<0 || pos.x>=worldW || pos.y<0 || pos.y>=worldH) {
                    alive = false;
                    break;
                }
            }
        }

        bool isAlive() const override { return alive; }

        bool isMoving() const override { return true; }
        int getSpeed() const override { return speed; }
        Direction getDirection() const override { return dir; }


};

class ParkedCar : public StaticObject {
    static int count;
    public:
        ParkedCar(Position p) : StaticObject(p, 'P', ObjectType::ParkedCar, "PARKED_CAR" + to_string(++count)) {}
};
int ParkedCar::count = 0;

class StopSign : public StaticObject {
    static int count;
    public:
        StopSign(Position p) : StaticObject(p, 'S', ObjectType::StopSign, "STOP_SIGN" + to_string(++count)) {}
};
int StopSign::count = 0;

enum class LightState { Red, Green, Yellow};

class TrafficLight : public StaticObject {
    static int count;
    public:
        TrafficLight(Position p) : StaticObject(p, '#', ObjectType::TrafficLight, "TRAFFIC_LIGHT" + to_string(++count)) {}

        void update(int tick, int worldW, int worldH, const vector<unique_ptr<WorldObject>>& objects) override {
            int cycle = tick % 60;
            if(cycle <20) { glyph = 'R';
            }
            else if(cycle <50) { glyph = 'G';
            }
            else { glyph = 'Y';
            }
        }
};
int TrafficLight::count = 0;

class Bike : public MovingObject {
    static int count;
    public:
        Bike(Position p, Direction d) : MovingObject(p, 'B', ObjectType::Bike, "BIKE" + to_string(++count), d, 1) {}
};
int Bike::count = 0;

class MovingCar : public MovingObject {
    static int count;
    public:
        MovingCar(Position p, Direction d) : MovingObject(p, 'C', ObjectType::MovingCar, "MOVINGCAR" + to_string(++count), d, 2) {}
};
int MovingCar::count = 0;

//------------------- Self-Driving Car (mhn peirakseis ta apo panw) -------------------//


int manhattanDistance(Position a , Position b ) {
    return abs(a.x - b.x) + abs(a.y - b.y);
}

Direction stepToward(Position from , Position to){
    if (to.x > from.x) return Direction::Right;
    if (to.x < from.x) return Direction::Left;
    if (to.y > from.y) return Direction::Down;
    if (to.y < from.y) return Direction::Up;

    return Direction::Right;
}


class NavigationSystem {
    private:
       vector<Position> targets;
       int currentIndex = 0;
    
    public:
       NavigationSystem(const vector<Position>& gpsTargets) : targets(gpsTargets) {}
      
       bool finished() const {
            return currentIndex >= (int)targets.size();
       }

       Position currentTarget() const {
            return targets[currentIndex];
       }

       void advanceIfReached(Position carPos) {
            if (finished()) return;

            if (carPos.x == currentTarget().x &&  carPos.y == currentTarget().y) {
                currentIndex++;
            }
       }

       Direction decideDeriction(Position carPos) const {
            return stepToward(carPos,currentTarget());
       }
};

enum class SpeedState {STOPPED,HALF_SPEED,FULL_SPEED};



//------------------- sensors --------------------//

Position forwardVec(Direction d) {
    if ( d==Direction::Right) return Position{+1,0};
    if ( d==Direction::Left)  return Position{-1,0};
    if ( d==Direction::Up)    return Position{0,-1};
    if ( d==Direction::Down)  return Position{0,+1};
    return {0,0};
}

Position rightVec(Direction d) {
    if ( d==Direction::Right) return Position{0,+1};
    if ( d==Direction::Left)  return Position{0,-1};
    if ( d==Direction::Up)    return Position{+1,0};
    if ( d==Direction::Down)  return Position{-1,0};
    return {0,0};
}

double clamp01(double x) {
    if (x < 0.0) return 0.0;
    if (x > 1.0) return 1.0;
    return x;
}

double noise05() {
    double u = double(rand()) / double(RAND_MAX);
    return (u - 0.5) * 0.1;
}

struct SensorReading {
    ObjectType type;
    string objectID;
    Position pos;
    int distance;
    double confidence;

    int speed = -1;
    Direction direction;
    string SignText = "";
    char TrafficLightColor = ' ';
};

class Sensor {
    public:
        virtual ~Sensor() = default;
        virtual vector<SensorReading> sense (
            const Position& carPos,
            Direction carDir,
            const vector<unique_ptr<WorldObject>>& objects
        ) = 0;
};

class LidarSensor : public Sensor {
    private:
        int range = 9;
    public:

        virtual vector<SensorReading> sense (
            const Position& carPos,
            Direction carDir,
            const vector<unique_ptr<WorldObject>>& objects
        ) override {
            (void)carDir;

            vector<SensorReading> readings;

            for(const auto& obj : objects) {
                Position objPos = obj->getPosition();

                if (objPos.x == carPos.x && objPos.y == carPos.y) {
                    continue;
                }

                int dist = manhattanDistance(carPos, objPos);
                if (dist > range) {
                    continue;
                }

                double baseAcc = 0.99;

                double distFactor = double(range - dist) / double(range);
                double confidence = clamp01(baseAcc * distFactor);

                SensorReading r;
                r.type = obj->getType();
                r.objectID = obj->getID();
                r.pos = objPos;
                r.distance = dist;
                r.confidence = confidence;
                
                readings.push_back(r);
            }
            return readings;
        }
};

class RadarSensor : public Sensor {
    private:
        int range = 12;
    
    public:

        vector<SensorReading>  sense(
            const Position& carPos,
            Direction carDir,
            const vector<unique_ptr<WorldObject>>& objects) override {
            
                vector<SensorReading> readings;

                for (const auto& obj : objects) {
                    if(!obj->isMoving()) continue;

                    Position p = obj->getPosition();
                    if (p.x == carPos.x && p.y == carPos.y) {
                        continue;
                    }

                    int dist = -1;

                    if (carDir == Direction::Right && p.y == carPos.y && p.x > carPos.x) dist = p.x - carPos.x;
                    else if (carDir == Direction::Left && p.y == carPos.y && p.x < carPos.x) dist = carPos.x - p.x;
                    else if (carDir == Direction::Up && p.x == carPos.x && p.y < carPos.y) dist = carPos.y - p.y;
                    else if (carDir == Direction::Down && p.x == carPos.x && p.y > carPos.y) dist = p.y - carPos.y;

                    if (dist < 1 || dist > range) {
                        continue;
                    }
                

                    double baseAcc = 0.95;
                    double distFactor = double(range - dist) / double(range);
                    double confidence = clamp01(baseAcc * distFactor);

                    SensorReading r;
                    r.type = obj->getType();
                    r.objectID = obj->getID();
                    r.pos = p;
                    r.distance = dist;
                    r.confidence = confidence;

                    r.speed = obj->getSpeed();
                    r.direction = obj->getDirection();

                    readings.push_back(r);
                }      
            
            return readings;
            }
};  

class CameraSensor : public Sensor {
    int range = 7;

    public:

        vector<SensorReading> sense(
            const Position& carPos,
            Direction carDir,
            const vector<unique_ptr<WorldObject>>& objects) override {
                vector<SensorReading> readings;

                Position f = forwardVec(carDir);
                Position rv = rightVec(carDir);

                for (const auto& obj : objects) {
                    Position p = obj->getPosition();
                    if (p.x == carPos.x && p.y == carPos.y) {
                        continue;
                    }

                    int rx = p.x - carPos.x;;
                    int ry = p.y - carPos.y;

                    int forward = rx * f.x + ry * f.y;
                    int right = rx * rv.x + ry * rv.y;
                    
                    if(forward < 1 || forward > range) {
                        continue;
                    }
                    if(abs(right) > 3) {
                        continue;
                    }
                    int dist = abs(rx) + abs(ry);

                    double baseAcc = 0.95;
                    double distFactor = double(range - dist) / double(range);
                    double confidence = clamp01(baseAcc * distFactor+ noise05());

                    SensorReading r;
                    r.type = obj->getType();
                    r.objectID = obj->getID();
                    r.pos = p;
                    r.distance = dist;
                    r.confidence = confidence;

                    if (obj->isMoving()) {
                        r.speed = obj->getSpeed();
                        r.direction = obj->getDirection();
                    }
                    if (obj->getType() == ObjectType::StopSign) {
                        r.SignText = "STOP";
                    }
                    else if (obj->getType() == ObjectType::TrafficLight) {
                        r.TrafficLightColor = obj->getGlyph();
                    }

                    readings.push_back(r);
                }
            return readings;
            }
            
};

class SensorFusionEngine {
    double minConfidenceThreshold;

    static bool hasValueSpeed(const SensorReading& r) { return r.speed != -1; }
    static bool hasValueLight(const SensorReading& r) { return r.TrafficLightColor != ' '; }
    static bool hasValueSign(const SensorReading& r) { return !r.SignText.empty(); }

public:
    SensorFusionEngine(double minThr = 0.55) : minConfidenceThreshold(minThr) {}

    vector<SensorReading> fuseSensorData(const vector<SensorReading>& all) {
        unordered_map<string, vector<SensorReading>> byId;

        for (const auto& r : all) {
            if (r.objectID.empty()) continue;
            byId[r.objectID].push_back(r);
        }

        vector<SensorReading> fused;
        fused.reserve(byId.size());

        for (auto& kv : byId) {
            const string& id = kv.first;
            auto& rs = kv.second;

            bool anyBike = false;
            for (auto& r : rs) if (r.type == ObjectType::Bike) { anyBike = true; break; }

            double maxConf = 0.0;
            for (auto& r : rs) maxConf = max(maxConf, r.confidence);

            if (!anyBike && maxConf < minConfidenceThreshold) continue;

            double wsum = 0.0;
            double xsum = 0.0, ysum = 0.0;
            double dsum = 0.0;

            const SensorReading* best = &rs[0];
            for (auto& r : rs) if (r.confidence > best->confidence) best = &r;

            unordered_map<int,double> typeW;
            for (auto& r : rs) {
                double w = max(0.0, r.confidence);
                wsum += w;
                xsum += w * r.pos.x;
                ysum += w * r.pos.y;
                dsum += w * r.distance;
                typeW[(int)r.type] += w;
            }

            ObjectType fusedType = best->type;
            double bestW = -1.0;
            for (auto& tw : typeW) {
                if (tw.second > bestW) { bestW = tw.second; fusedType = (ObjectType)tw.first; }
            }

            SensorReading out;
            out.objectID = id;
            out.type = fusedType;

            if (wsum > 0.0) {
                out.pos.x = (int) (xsum / wsum + 0.5);
                out.pos.y = (int) (ysum / wsum + 0.5);
                out.distance = (int) (dsum / wsum + 0.5);
            } else {
                out.pos = best->pos;
                out.distance = best->distance;
            }

            out.confidence = maxConf;

            int countSpeed = 0;
            double speedSum = 0.0;
            for (auto& r : rs) {
                if (hasValueSpeed(r)) { speedSum += r.speed; countSpeed++; }
            }
            out.speed = (countSpeed > 0) ? (int)(speedSum / countSpeed + 0.5) : -1;

            out.direction = best->direction;

            out.SignText = "";
            out.TrafficLightColor = ' ';

            for (auto& r : rs) {
                if (hasValueSign(r) && out.SignText.empty()) out.SignText = r.SignText;
                if (hasValueLight(r) && out.TrafficLightColor == ' ') out.TrafficLightColor = r.TrafficLightColor;
            }

            fused.push_back(out);
        }

        return fused;
    }
};


class SelfDrivingCar : public WorldObject {
   private:
      Direction dir = Direction::Right;
      SpeedState speed = SpeedState::FULL_SPEED;
      NavigationSystem nav;
      bool alive = true;
      int stopWaitTicks = 0;
      string lastStopSignID = "";
      int redLightWaitTicks = 0;
      string lastTrafficLightID = "";

      SensorFusionEngine fusion = SensorFusionEngine(0.55);

    public:
      SelfDrivingCar(Position start, const vector<Position>& gpsTargets) 
      : WorldObject(start,'@',ObjectType::SelfDrivingCar,"SELF:1") , nav(gpsTargets) {
            sensors.push_back(make_unique<LidarSensor>());
            sensors.push_back(make_unique<RadarSensor>());
            sensors.push_back(make_unique<CameraSensor>());
      }
      
      bool isAlive() const override{
           return alive;
      }

        bool isMoving() const override { return true; }
        int getSpeed() const override {
            if (speed == SpeedState::STOPPED) return 0;
            if (speed == SpeedState::HALF_SPEED) return 1;
        return 2;
    }
    Direction getDirection() const override { return dir; }

      void update(int tick ,int WorldW, int WorldH, const vector<unique_ptr<WorldObject>>& objects) override {
        (void)tick;

        if (nav.finished()) {
            speed = SpeedState::STOPPED;
            return;
        }

        nav.advanceIfReached(pos);
        if (nav.finished()) {
            speed = SpeedState::STOPPED;
            return;
        }

        dir = nav.decideDeriction(pos);

        int gpsDist = manhattanDistance(pos, nav.currentTarget());

        vector<SensorReading> allReadings;

        for (const auto& sensor : sensors) {
            vector<SensorReading> r = sensor->sense(pos,dir,objects);
            allReadings.insert(allReadings.end(), r.begin(), r.end());
        }

        if (stopWaitTicks > 0) {
            speed = SpeedState::STOPPED;
            stopWaitTicks--;
            return;
        }

        if (redLightWaitTicks > 0) {
            speed = SpeedState::STOPPED;
            redLightWaitTicks--;
            return;
        }

        bool redClose = false;
        bool yellowClose = false;
        bool obstacleClose = false;

        auto forwardDist = [&](Position p) {
            Position f = forwardVec(dir);
            return (p.x - pos.x) * f.x + (p.y - pos.y) * f.y;
        };

        auto fusedReadings = fusion.fuseSensorData(allReadings);

        for(const auto& r : fusedReadings) {
            int fwd = forwardDist(r.pos);
            if (fwd <= 0) continue;

            auto inLane = [&](Position p) {
                if (dir == Direction::Right || dir == Direction::Left) return p.y == pos.y;
                else {
                    return p.x == pos.x;
                }
            };

            

            if(r.type == ObjectType::TrafficLight && inLane(r.pos)&& fwd <=3) {
                if(r.TrafficLightColor == 'R') redClose = true; {
                    if(r.objectID != lastTrafficLightID) {
                        lastTrafficLightID = r.objectID;
                        redLightWaitTicks = 10;
                    }
                }
                if(r.TrafficLightColor == 'Y') yellowClose = true;
            }
            if ((r.type == ObjectType::MovingCar || r.type == ObjectType::Bike) && fwd <=2) {
                obstacleClose = true;
            }
            if(r.type == ObjectType::StopSign && inLane(r.pos) && fwd <= 3) {
                if(r.objectID != lastStopSignID) {
                    lastStopSignID = r.objectID;
                    stopWaitTicks = 10;
                    speed = SpeedState::STOPPED;
                }
            }
        }

        

        if(redClose || obstacleClose) {
            speed = SpeedState::STOPPED;
        }
        else if (yellowClose || gpsDist <=5) {
            speed = SpeedState::HALF_SPEED;
        }
        else {
            speed = SpeedState::FULL_SPEED;
        }

        SensorInfo.clear();
        SensorInfo += "Sensors:\n";

        for (const auto& r : allReadings) {
            SensorInfo += "- Detected " + r.objectID + " at (" + to_string(r.pos.x) + "," + to_string(r.pos.y) + ")"
                          + " Distance: " + to_string(r.distance)
                          + " Confidence: " + to_string(int(r.confidence * 100)) + "%\n";

            if(r.speed != -1) {
                SensorInfo += "  Speed: " + to_string(r.speed) + " Direction: ";
                switch(r.direction) {
                    case Direction::Up: SensorInfo += "Up"; break;
                    case Direction::Down: SensorInfo += "Down"; break;
                    case Direction::Left: SensorInfo += "Left"; break;
                    case Direction::Right: SensorInfo += "Right"; break;
                }
                SensorInfo += "\n";
            }
        }
           
        int steps = 0;
        if (speed == SpeedState::HALF_SPEED) steps = 1;
        if (speed == SpeedState::FULL_SPEED) steps = 2;
        
        for (int i = 0 ; i < steps ; i++) {
            if (dir == Direction::Right) pos.x++;
            else if (dir == Direction::Left) pos.x--;
            else if (dir == Direction::Up) pos.y--;
            else if (dir == Direction::Down) pos.y++;

            if (pos.x < 0 || pos.x >= WorldW || pos.y < 0 || pos.y >= WorldH)  {
            alive = false;
            break;
            }

            nav.advanceIfReached(pos);
            if(nav.finished()) {
                speed = SpeedState::STOPPED;
                break;
            }
        }

       
    }

    vector<unique_ptr<Sensor>> sensors;
};

int main() {
    srand((unsigned)time(nullptr));

    GridWorld world(35, 15);

    world.addObject(make_unique<TrafficLight>(Position{10,7}));
    world.addObject(make_unique<TrafficLight>(Position{22,7}));
    world.addObject(make_unique<TrafficLight>(Position{28,10}));

    world.addObject(make_unique<StopSign>(Position{14,7}));
    world.addObject(make_unique<StopSign>(Position{25,7}));

    world.addObject(make_unique<ParkedCar>(Position{8,6}));
    world.addObject(make_unique<ParkedCar>(Position{8,8}));
    world.addObject(make_unique<ParkedCar>(Position{12,6}));
    world.addObject(make_unique<ParkedCar>(Position{12,8}));

    world.addObject(make_unique<ParkedCar>(Position{20,6}));
    world.addObject(make_unique<ParkedCar>(Position{20,8}));
    world.addObject(make_unique<ParkedCar>(Position{24,6}));
    world.addObject(make_unique<ParkedCar>(Position{24,8}));

    world.addObject(make_unique<ParkedCar>(Position{27,9}));
    world.addObject(make_unique<ParkedCar>(Position{29,9}));
    world.addObject(make_unique<ParkedCar>(Position{27,13}));
    world.addObject(make_unique<ParkedCar>(Position{29,13}));

    world.addObject(make_unique<MovingCar>(Position{6,0}, Direction::Down));
    world.addObject(make_unique<MovingCar>(Position{18,14}, Direction::Up));

    world.addObject(make_unique<Bike>(Position{32,0}, Direction::Down));
    world.addObject(make_unique<Bike>(Position{2,14}, Direction::Up));

    vector<Position> gps = {
        {9,7},
        {13,7},
        {21,7},
        {26,7},
        {28,11},
        {33,11}
    };

    world.addObject(make_unique<SelfDrivingCar>(Position{0,7}, gps));

    cout << "\033[2J\033[H";
    for (int tick = 0; tick < 160; tick++) {
        world.update(tick);
        world.draw();
        this_thread::sleep_for(chrono::milliseconds(220));
    }
    return 0;
}
