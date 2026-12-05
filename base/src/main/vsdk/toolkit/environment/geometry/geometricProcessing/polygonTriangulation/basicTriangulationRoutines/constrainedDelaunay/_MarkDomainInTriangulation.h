// Copyright (c) 2022  GeometryFactory (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// $URL$
// $Id$
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
//
// Author(s)     : Andreas Fabri

#ifndef CGAL_MARK_DOMAIN_IN_TRIANGULATION_H
#define CGAL_MARK_DOMAIN_IN_TRIANGULATION_H

#include "java/util/ArrayDeque.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/triangulationDataStructure/_HandleMap.h"

template <typename CT>
void
markDomainInTriangulation(CT& ct,
                          _HandleMap<typename CT::FaceHandle,int>& nestingLevel,
                          typename CT::FaceHandle start,
                          int index,
                          java::ArrayDeque<typename CT::Edge>& border)
{
  typedef typename CT::FaceHandle FaceHandle;
  typedef typename CT::Edge Edge;

  if(nestingLevel.get(start) != -1){
    return;
  }
  java::ArrayDeque<FaceHandle> queue;
  queue.addLast(start);

  while(! queue.isEmpty()){
    FaceHandle fh = queue.removeFirst();
    if(nestingLevel.get(fh) == -1){
      nestingLevel.get(fh) = index;
      if(index %2 == 1){
        fh->setInDomain(true);
      }
      for(int i = 0; i < 3; i++){
        Edge e(fh,i);
        FaceHandle n = fh->neighbor(i);
        if(nestingLevel.get(n) == -1){
          if(ct.isConstrained(e)) border.addLast(e);
          else queue.addLast(n);
        }
      }
    }
  }
}

//explore set of facets connected with non constrained edges,
//and attribute to each such set a nesting level.
//We start from facets incident to the infinite vertex, with a nesting
//level of 0. Then we recursively consider the non-explored facets incident
//to constrained edges bounding the former set and increase the nesting level by 1.
//Facets in the domain are those with an odd nesting level.
template <typename CT>
void
markDomainInTriangulation(CT& cdt)
{
  typedef typename CT::FaceHandle FaceHandle;
  typedef typename CT::Edge Edge;

  _HandleMap<FaceHandle,int> nestingLevel(-1);

  for(FaceHandle f : cdt.allFaceHandles()){
    f->setInDomain(false);
  }

  java::ArrayDeque<Edge> border;
  markDomainInTriangulation(cdt, nestingLevel, cdt.infiniteFace(), 0, border);
  while(! border.isEmpty()){
    Edge e = border.removeFirst();
    FaceHandle n = e.first->neighbor(e.second);
    if(nestingLevel.get(n) == -1){
      markDomainInTriangulation(cdt, nestingLevel, n, nestingLevel.get(e.first)+1, border);
    }
  }
}

#endif // CGAL_MARK_DOMAIN_IN_TRIANGULATION_H
