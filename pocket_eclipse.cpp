// Build: g++ -std=c++17 -O2 -Wall -Wextra pocket_eclipse.cpp -o pocket_eclipse
// Run ./pocket_eclipse --help to explore the observatory.
#include <algorithm>
#include <chrono>
#include <cmath>
#include <csignal>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string>
#include <string_view>
#include <thread>

#if defined(__unix__) || defined(__APPLE__)
#include <sys/ioctl.h>
#include <unistd.h>
#endif

namespace {

struct Vec {
    double x, y, z;

    Vec operator+(Vec other) const { return {x + other.x, y + other.y, z + other.z}; }
    Vec operator-(Vec other) const { return {x - other.x, y - other.y, z - other.z}; }
    Vec operator*(double scale) const { return {x * scale, y * scale, z * scale}; }
};

double dot(Vec a, Vec b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

Vec unit(Vec v) {
    return v * (1.0 / std::sqrt(dot(v, v)));
}

Vec mix(Vec a, Vec b, double t) {
    return a * (1.0 - t) + b * t;
}

double smooth(double low, double high, double value) {
    const double t = std::clamp((value - low) / (high - low), 0.0, 1.0);
    return t * t * (3.0 - 2.0 * t);
}

constexpr double miss = std::numeric_limits<double>::infinity();
constexpr Vec eye{0.0, 0.0, 5.4};
const Vec sun = unit({-0.85, 0.13, 0.51});
const Vec pole = unit({-0.32, 0.82, 0.48});
const Vec orbitX = unit({pole.y, -pole.x, 0.0});
const Vec orbitY{pole.y * orbitX.z - pole.z * orbitX.y,
                 pole.z * orbitX.x - pole.x * orbitX.z,
                 pole.x * orbitX.y - pole.y * orbitX.x};
// The moon's orbital plane contains the light direction so eclipses happen each orbit.
const Vec moonStart = unit({0.92, 0.37, 0.08});
const Vec moonTangent = unit(sun - moonStart * dot(moonStart, sun));

struct Sphere {
    Vec center;
    double radius;

    double hit(Vec origin, Vec direction) const {
        const Vec offset = origin - center;
        const double b = dot(offset, direction);
        const double discriminant = b * b - dot(offset, offset) + radius * radius;
        if (discriminant < 0.0) {
            return miss;
        }
        const double root = std::sqrt(discriminant);
        const double near = -b - root;
        const double far = -b + root;
        return near > 0.0001 ? near : (far > 0.0001 ? far : miss);
    }
};

constexpr Sphere planet{{0.0, 0.0, 0.0}, 1.0};

// A fixed sky seed keeps the stars still while the objects move.
std::uint32_t starSeed(int x, int y) {
    auto seed = static_cast<std::uint32_t>(x) * 0x9e3779b9u
              ^ static_cast<std::uint32_t>(y) * 0x85ebca6bu;
    seed ^= seed >> 16;
    seed *= 0x7feb352du;
    seed ^= seed >> 15;
    seed *= 0x846ca68bu;
    return seed ^ (seed >> 16);
}

Vec sky(double x, double y) {
    const double dustLane = 0.64 * x + y + 0.17 + 0.06 * std::sin(7.0 * x);
    const double dust = std::exp(-10.0 * dustLane * dustLane);
    const double clouds = 0.55 + 0.25 * std::sin(12.0 * x + 8.0 * y)
                               + 0.20 * std::cos(22.0 * y - 3.0 * x);
    Vec color = Vec{0.019, 0.023, 0.061} + Vec{0.092, 0.051, 0.135} * (dust * clouds);

    const double cellX = x * 32.0;
    const double cellY = y * 32.0;
    const auto ix = static_cast<int>(std::floor(cellX));
    const auto iy = static_cast<int>(std::floor(cellY));
    const auto seed = starSeed(ix, iy);
    if ((seed & 15u) < 3u) {
        const double dx = cellX - ix - (0.20 + ((seed >> 4) & 31u) / 52.0);
        const double dy = cellY - iy - (0.20 + ((seed >> 9) & 31u) / 52.0);
        const double power = ((seed >> 14) & 255u) / 255.0;
        const double distance = std::sqrt(dx * dx + dy * dy);
        const double star = (1.0 - smooth(0.025, 0.11 + 0.08 * power, distance))
                          * (0.27 + 0.90 * power);
        const Vec starlight = (seed & 0x10000000u) ? Vec{0.65, 0.82, 1.0}
                                                   : Vec{1.0, 0.75, 0.55};
        color = color + starlight * star;
    }
    return color;
}

Vec planetColor(Vec normal, Vec direction, double phase, bool inShadow) {
    const double latitude = dot(normal, pole);
    const double longitude = std::atan2(dot(normal, orbitY), dot(normal, orbitX));
    const double wind = std::sin(4.0 * longitude + 9.0 * latitude - 1.5 * phase)
                      + 0.45 * std::sin(13.0 * longitude - 28.0 * latitude);
    const double warp = (1.0 - smooth(0.78, 1.0, std::abs(latitude))) * wind;
    const double belts = 0.5 + 0.5 * std::sin(39.0 * latitude + 1.1 * warp);
    const double haze = smooth(0.58, 0.98, belts);
    const Vec gas = mix({0.065, 0.36, 0.43}, {0.54, 0.91, 0.80}, haze);
    const double light = std::max(0.0, dot(normal, sun)) * (inShadow ? 0.12 : 1.0);
    const double rim = std::pow(1.0 + dot(normal, direction), 2.6);
    return gas * (0.14 + 0.82 * light) + Vec{0.15, 0.74, 1.0} * (rim * (0.14 + light));
}

Vec moonColor(Vec point, Vec normal) {
    static const struct {
        Vec center;
        double radius;
    } craters[] = {
        {unit({-0.52, 0.35, 0.78}), 0.32},
        {unit({-0.25, -0.34, 0.88}), 0.25},
        {unit({0.23, 0.44, 0.84}), 0.19},
        {unit({0.49, -0.47, 0.76}), 0.28},
        {unit({-0.70, -0.23, 0.68}), 0.15},
        {unit({0.53, 0.55, -0.65}), 0.28},
    };

    double rock = 0.76 + 0.07 * std::sin(17.0 * normal.x + 8.0 * normal.z)
                             * std::cos(15.0 * normal.y);
    for (const auto& crater : craters) {
        const Vec offset = normal - crater.center;
        const double distance = std::sqrt(dot(offset, offset)) / crater.radius;
        const double basin = 1.0 - smooth(0.65, 0.96, distance);
        const double rim = smooth(0.68, 0.92, distance) * (1.0 - smooth(0.92, 1.20, distance));
        rock += 0.26 * rim - 0.32 * basin;
    }
    const double light = planet.hit(point, sun) < miss ? 0.0 : std::max(0.0, dot(normal, sun));
    return Vec{0.92, 0.89, 0.83} * (rock * (0.085 + 0.95 * light));
}

Vec ringColor(Vec point, double radius, Vec background, const Sphere& moon) {
    const double edge = smooth(1.22, 1.31, radius) * (1.0 - smooth(2.05, 2.17, radius));
    const double gap = 1.0 - 0.93 * (1.0 - smooth(0.012, 0.035, std::abs(radius - 1.77)));
    const double grooves = 0.72 + 0.14 * std::cos(radius * 104.0)
                               + 0.14 * std::sin(radius * 59.0);
    const double opacity = edge * gap * grooves;
    const bool inShadow = planet.hit(point, sun) < miss || moon.hit(point, sun) < miss;
    const Vec ice = mix({0.98, 0.56, 0.25}, {0.94, 0.82, 0.73}, smooth(1.4, 1.98, radius));
    return mix(background, ice * (inShadow ? 0.17 : 1.0), opacity);
}

class Scene {
public:
    explicit Scene(double phase)
        : phase_(phase),
          moon_{(moonStart * std::cos(phase) + moonTangent * std::sin(phase)) * 2.45, 0.23} {}

    Vec sample(double x, double y) const {
        const Vec direction = unit({x, y, -2.48});
        const double planetHit = planet.hit(eye, direction);
        const double moonHit = moon_.hit(eye, direction);
        const double front = std::min(planetHit, moonHit);
        Vec color;
        if (front == miss) {
            color = sky(x, y);
            const Vec nearest = eye - direction * dot(eye, direction);
            const double height = std::sqrt(dot(nearest, nearest)) - planet.radius;
            const double airglow = 0.34 * std::exp(-24.0 * height);
            const double light = std::clamp(dot(nearest, sun) + 0.35, 0.15, 1.0);
            color = color + Vec{0.11, 0.68, 1.0} * (airglow * light);
        } else {
            const Vec point = eye + direction * front;
            if (planetHit < moonHit) {
                color = planetColor(unit(point), direction, phase_, moon_.hit(point, sun) < miss);
            } else {
                color = moonColor(point, unit(point - moon_.center));
            }
        }

        // The translucent rings can lie on either side of the nearest solid surface.
        const double angle = dot(direction, pole);
        if (std::abs(angle) > 0.0001) {
            const double ringHit = -dot(eye, pole) / angle;
            if (ringHit > 0.0 && ringHit < front) {
                const Vec point = eye + direction * ringHit;
                const double radius = std::sqrt(dot(point, point));
                if (radius > 1.22 && radius < 2.17) {
                    color = ringColor(point, radius, color, moon_);
                }
            }
        }
        return color;
    }

private:
    double phase_;
    Sphere moon_;
};

int channel(double value) {
    return static_cast<int>(std::clamp(value, 0.0, 1.0) * 255.0 + 0.5);
}

struct View {
    int width, height;
    double pixelAspect = 1.0;

    Vec pixel(const Scene& scene, int column, int row) const {
        constexpr double verticalSpan = 1.73;
        const double step = verticalSpan / height;
        return scene.sample((column + 0.5 - width * 0.5) * step * pixelAspect,
                            (height * 0.5 - row - 0.5) * step);
    }
};

void writePpm(const Scene& scene) {
    constexpr View view{960, 540};
    std::cout << "P3\n" << view.width << ' ' << view.height << "\n255\n";
    for (int row = 0; row < view.height; ++row) {
        for (int col = 0; col < view.width; ++col) {
            const Vec c = view.pixel(scene, col, row);
            std::cout << channel(c.x) << ' ' << channel(c.y) << ' ' << channel(c.z) << '\n';
        }
    }
}

struct Terminal {
    int columns = 88;
    int rows = 22;
    bool ansi = false;
    bool color = false;

    Terminal() {
#if defined(__unix__) || defined(__APPLE__)
        const char* term = std::getenv("TERM");
        ansi = isatty(STDOUT_FILENO) && term && *term && std::string_view(term) != "dumb";
        color = ansi && !std::getenv("NO_COLOR");
        struct winsize size {};
        if (ansi && ioctl(STDOUT_FILENO, TIOCGWINSZ, &size) == 0
                 && size.ws_col > 1 && size.ws_row > 0) {
            const int availableRows = std::max(1, size.ws_row - 2);
            columns = std::min({112, size.ws_col - 1, availableRows * 4});
            rows = std::min(availableRows, (columns + 3) / 4);
        }
#endif
    }
};

void appendColor(std::string& line, const char* escape, Vec color) {
    line += escape;
    line += std::to_string(channel(color.x)) + ';' + std::to_string(channel(color.y)) + ';'
          + std::to_string(channel(color.z)) + 'm';
}

void draw(const Scene& scene, const Terminal& terminal, bool finalFrame) {
    constexpr std::string_view shades = " .:-=+*#%@";
    const View view{terminal.columns, terminal.rows * (terminal.color ? 2 : 1),
                    terminal.color ? 1.0 : 0.5};
    std::string frame;
    for (int row = 0; row < terminal.rows; ++row) {
        for (int col = 0; col < terminal.columns; ++col) {
            if (terminal.color) {
                appendColor(frame, "\x1b[38;2;", view.pixel(scene, col, row * 2));
                appendColor(frame, "\x1b[48;2;", view.pixel(scene, col, row * 2 + 1));
                frame += "\xe2\x96\x80";  // Upper half block, one RGB pixel on each half.
            } else {
                const Vec color = view.pixel(scene, col, row);
                const double gray = std::clamp(dot(color, {0.21, 0.72, 0.07}) * 1.15, 0.0, 1.0);
                frame += shades[static_cast<std::size_t>(gray * (shades.size() - 1))];
            }
        }
        if (terminal.color) {
            frame += "\x1b[0m";
        }
        if (row + 1 < terminal.rows || finalFrame) {
            frame += '\n';
        }
    }
    std::cout << frame << std::flush;
}

volatile std::sig_atomic_t interrupted = 0;

void interrupt(int) {
    interrupted = 1;
}

void animate(const Terminal& terminal, double phase) {
    std::signal(SIGINT, interrupt);
    const auto start = std::chrono::steady_clock::now();
    for (int frame = 0; frame < 96 && !interrupted && std::cout; ++frame) {
        if (frame != 0) {
            if (terminal.rows > 1) {
                std::cout << "\x1b[" << terminal.rows - 1 << "F";
            } else {
                std::cout << '\r';
            }
        }
        draw(Scene(phase + frame * 0.065), terminal, false);
        std::this_thread::sleep_until(start + std::chrono::milliseconds((frame + 1) * 83));
    }
    std::cout << '\n';
}

constexpr std::string_view help =
    "Pocket Eclipse\n"
    "  pocket_eclipse              Render a still in the terminal\n"
    "  pocket_eclipse --animate    Watch one orbit in about eight seconds (Ctrl-C to stop)\n"
    "  pocket_eclipse --ppm > eclipse.ppm   Export a 960 x 540 image\n"
    "  pocket_eclipse --help       Show these options\n";

}  // namespace

int main(int argc, char* argv[]) {
    constexpr double openingPhase = 0.25;
    const std::string_view option = argc > 1 ? argv[1] : "";
    if (argc > 2) {
        std::cerr << help;
        return 2;
    }
    if (argc == 1) {
        draw(Scene(openingPhase), Terminal{}, true);
    } else if (option == "--help") {
        std::cout << help;
    } else if (option == "--ppm") {
        writePpm(Scene(openingPhase));
    } else if (option == "--animate") {
        const Terminal terminal;
        if (!terminal.ansi) {
            std::cerr << "Animation needs an ANSI terminal. Run without --animate for a still.\n";
            return 2;
        }
        animate(terminal, openingPhase);
    } else {
        std::cerr << help;
        return 2;
    }
    std::cout.flush();
    return std::cout ? 0 : 1;
}
