#include "seasonswap_main.hpp"
#include "pix/metrics/Metric.hpp"
int main(int argc, char** argv) {
    return app::run_with_metric("euclidean", argc, argv);
}
