#include <fmt/core.h>
#include <omp.h>
#include <vector>
#include <fmt/ranges.h>
#include <map>
#include <algorithm>

int main(int argsc, char** argv) {
    
    /* fmt::println("---------------------- region apralela");

    #pragma omp parallel 
    {
        int thread_count = omp_get_num_threads();
        int thread_id = omp_get_thread_num();

        fmt::println("Goodbye serial world, hello OPenMP");
        fmt::println("I have {} thread(s) and my thread_id is {}", 
            thread_count, thread_id);
    }

    fmt::println("---------------------- region paralela num_threads(2)");

    #pragma omp parallel num_threads(2)
    {
        int thread_count = omp_get_num_threads();
        int thread_id = omp_get_thread_num();

        fmt::println("Goodbye serial world, hello OPenMP");
        fmt::println("I have {} thread(s) and my thread_id is {}", 
            thread_count, thread_id);
    }

    fmt::println("---------------------- region paralela master thread");

    #pragma omp parallel
    {
        int thread_id = omp_get_thread_num();

        #pragma omp master
        {
            int threads_count = omp_get_num_threads();
            fmt::println("I have {} threads", threads_count);
        }

        // barra de sincronizacion
        #pragma omp barrier
        fmt::println("MY thread is {}", thread_id);
    }
 */
    fmt::println("------------------------------ region paralela for");
    std::vector<int> datos;
    for(int i=0;i<10; i++) {
        datos.push_back(i);
    }

    #pragma omp parallel for num_threads(2)
    for(int i = 0;i< datos.size(); i++){
        int thread_id = omp_get_thread_num();
        fmt::println("My thread_id is {} and datos [{}] = {}", thread_id, i, datos[i]);

    }

    fmt::println("lol");

    std::map<int, std::vector<int>> datos_map;
    datos_map[0] = {};
    datos_map[1] = {};

    #pragma omp parallel num_threads(2)
    {
        int thread_id = omp_get_thread_num();

        #pragma  omp for
        for(int i = 0;i< datos.size(); i++){
        // fmt::println("My thread_id is {} and datos [{}] = {}", thread_id, i, datos[i]);
        datos_map[thread_id].push_back(datos[i]);
        fmt::println("My thread_id is {} and datos [{}] = {}", thread_id, i, datos[i]);
        }
    }

    for(auto it:datos_map){
        fmt::println("datos_map [{}] = {}", it.first, it.second);
    }
    
    std::for_each(datos_map.begin(), datos_map.end(),
    [](const std::pair<int, std::vector<int>> & it) {
    fmt::println("datos_map[{}] = {}", it.first, it.second);
    });

    return 0;
}
